/* The full capacity test: fills the free space with files of its own, reads everything back, deletes it.
 * A counterfeit card reports more space than it has. Written past its real end it loses data, older files included:
 * hence the warning, and after every file the test looks whether the first ones are still intact and stops if not. */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <psppower.h>
#include <string.h>
#include "app.h"

#ifdef FAKE_FILL /* a few MB for tests in an emulator */
enum { CHUNK = 256 * 1024, FILE_CHUNKS = 32, RESERVE_MB = 32, MAX_FILES = 3 };
#else
enum { CHUNK = 256 * 1024, FILE_CHUNKS = 4096, RESERVE_MB = 32, MAX_FILES = 1000 }; /* 1 GB each */
#endif
static unsigned buf[CHUNK / 4] __attribute__((aligned(64)));

typedef struct { int reading, error, low; unsigned at, chunks, bad, first_bad; unsigned long long us[2]; unsigned done[2]; } Run;

static void file_name(char *path, int n, int i) { snprintf(path, n, "%shealth-fill-%03d.tmp", folder, i); }

void fill_clean(void) /* also at the start of the program: left over if the PSP went off in the middle */
{
    char path[240];
    int n = 0, gone = 0;
    for (SceIoStat st; n < MAX_FILES; n++) {
        file_name(path, sizeof path, n);
        if (sceIoGetstat(path, &st) < 0)
            break;
    }
    for (int i = n - 1; i >= 0; i--) { /* the last one first: a cut in here leaves no hole in the numbers */
        file_name(path, sizeof path, i);
        gone += sceIoRemove(path) >= 0;
    }
    if (n)
        note("fill: %d of %d files removed", gone, n);
}

static unsigned free_mb(void)
{
    struct { unsigned clusters, free, sectors, sector_size, per_cluster; } info;
    void *p = &info;
    char dev[8] = "ms0:";
    memset(&info, 0, sizeof info);
    if (!strncmp(folder, "ef0:", 4))
        strcpy(dev, "ef0:");
    int e = sceIoDevctl(dev, 0x02425818, &p, sizeof p, NULL, 0);
    if (e < 0)
        note("fill: free space unknown %08x", e);
    return e < 0 ? 0 : (unsigned)((unsigned long long)info.free * info.per_cluster * info.sector_size >> 20);
}

static unsigned seed(unsigned chunk) { chunk = (chunk + 1) * 2654435761u; return chunk ^ chunk >> 13; }
static inline unsigned word(unsigned s, unsigned i) { return (i ^ i >> 7) * 2246822519u + s; }

static int right(unsigned chunk)
{
    unsigned s = seed(chunk), bad = 0;
    for (unsigned i = 0; i < CHUNK / 4; i++)
        bad |= buf[i] ^ word(s, i);
    return !bad;
}

static void wrong(Run *r, unsigned chunk)
{
    unsigned s = seed(chunk), words = 0, first = 0;
    for (unsigned i = CHUNK / 4; i-- > 0;)
        if (buf[i] != word(s, i))
            words++, first = i;
    if (r->bad < 20)
        note("fill: wrong block at %u KB while %s: %u of %u words, first at word %u: %08x, not %08x", chunk * (CHUNK / 1024), r->reading ? "reading" : "writing", words, CHUNK / 4, first, buf[first], word(s, first));
    if (!r->bad++ || chunk < r->first_bad)
        r->first_bad = chunk;
}

static int on_battery(void)
{
    Battery b = battery_read();
    return b.present && !b.plugged;
}

static int step(const Run *r) /* 0: stop */
{
    unsigned mb = r->at / 4, all = r->chunks / 4;
    header(T("Full capacity", "Tam kapasite"));
    for (int i = 0; i < 2; i++) {
        int y = 46 + i * 50, on = r->reading == i;
        gfx_panel(12, y, 456, 44, 8, C_PANEL, on ? C_ACCENT : C_LINE);
        gfx_text(F_BOLD, 28, y + 14, C_TEXT, "%s", i ? T("Read back", "Geri okuma") : T("Write", "Yazma"));
        gfx_bar(130, y + 19, 230, 6, on ? mb : i < r->reading ? 1 : 0, on ? (all ? all : 1) : 1, C_ACCENT);
        unsigned v = r->us[i] ? (unsigned)((unsigned long long)r->done[i] * CHUNK * 10000000 / r->us[i] >> 20) : 0;
        if (v)
            gfx_right(F_BODY, 456, y + 14, C_TEXT, "%u%s%u MB/s", v / 10, T(".", ","), v % 10);
    }
    gfx_text(F_BODY, 16, 154, C_TEXT, T("%u of %u MB", "%u / %u MB"), mb, all);
    if (r->done[r->reading] > 200) {
        unsigned long long per = r->us[r->reading] / r->done[r->reading], left = per * (r->chunks - r->at);
        if (!r->reading)
            left += per * r->chunks; /* reading takes about as long */
        unsigned min = (unsigned)(left / 60000000) + 1;
        gfx_right(F_BODY, 464, 154, C_TEXT, T("about %u h %02u min left", "yaklaşık %u sa %02u dk kaldı"), min / 60, min % 60);
    }
    gfx_text(F_BODY, 16, 176, r->bad ? C_RED : C_GREEN, T("Wrong blocks: %u", "Hatalı blok: %u"), r->bad);
    gfx_text(F_BODY, 16, 206, C_AMBER, "%s", T("Do not remove the card and do not switch the PSP off.", "Kartı çıkarma ve PSP'yi kapatma."));
    if (on_battery())
        gfx_text(F_BODY, 16, 224, C_AMBER, "%s", T("Running on the battery: plugging in the charger is recommended.", "Pille çalışıyor: şarj aletini takman önerilir."));
    hint(12, B_CIRCLE, T("Stop (hold)", "Durdur (basılı tut)"));
    show();
    pressed();
    return !quit && !(pad.Buttons & PSP_CTRL_CIRCLE);
}

static int battery_low(void)
{
    Battery b = battery_read();
    return b.present && !b.plugged && ((b.percent >= 0 && b.percent < 20) || battery_empty(3550));
}

static int first_chunks(Run *r, int files) /* are the beginnings of all files so far still there? */
{
    char path[240];
    for (int i = 0; i < files; i++) {
        file_name(path, sizeof path, i);
        SceUID f = sceIoOpen(path, PSP_O_RDONLY, 0);
        int n = f < 0 ? f : sceIoRead(f, buf, CHUNK);
        if (f >= 0)
            sceIoClose(f);
        if (n != CHUNK || !right(i * FILE_CHUNKS))
            wrong(r, i * FILE_CHUNKS);
    }
    return !r->bad;
}

static int confirm(unsigned mb) /* 1: go */
{
    while (!quit) {
        unsigned p = pressed();
        if (p & PSP_CTRL_CIRCLE)
            return 0;
        if (p & PSP_CTRL_TRIANGLE && mb && !battery_low())
            return 1;
        header(T("Full capacity", "Tam kapasite"));
        gfx_panel(12, 38, 456, 200, 8, C_PANEL, C_RED);
        gfx_text(F_BOLD, 28, 48, C_RED, "%s", T("Copy everything on the card to a PC first!", "Önce karttaki her şeyi PC'ye kopyala!"));
        gfx_text(F_BODY, 28, 70, C_TEXT, "%s", T("On a counterfeit card this test can destroy your games and saves.", "Kart sahteyse bu test oyunlarını ve kayıtlarını bozabilir."));
        gfx_text(F_BODY, 28, 94, C_TEXT, "%s", T("It fills the free space with its own files, reads them back and deletes", "Boş alanı kendi dosyalarıyla doldurur, geri okur ve siler."));
        gfx_text(F_BODY, 28, 112, C_TEXT, "%s", T("them. It finds cards that are smaller than they claim.", "Söylediğinden küçük olan sahte kartları bulur."));
        if (mb)
            gfx_text(F_BODY, 28, 136, C_TEXT, T("To test: %u MB. At 10 MB/s that is about %u h %02u min.", "Test edilecek: %u MB. 10 MB/s hızda yaklaşık %u sa %02u dk."), mb, mb / 5 / 3600, mb / 5 % 3600 / 60);
        else
            gfx_text(F_BODY, 28, 136, C_AMBER, "%s", T("Not enough free space, or it could not be read.", "Boş alan yetersiz ya da okunamadı."));
        if (on_battery())
            gfx_text(F_BODY, 28, 160, C_AMBER, "%s", T("Plugging in the charger is recommended: this can take hours.", "Şarj aletini takman önerilir: test saatler sürebilir."));
        else
            gfx_text(F_BODY, 28, 160, C_GREEN, "%s", T("The charger is plugged in.", "Şarj aleti takılı."));
        gfx_text(F_SMALL, 28, 184, C_DIM, "%s", T("If the PSP goes off in the middle, start this program again:", "PSP ortada kapanırsa bu programı yeniden aç:"));
        gfx_text(F_SMALL, 28, 198, C_DIM, "%s", T("it removes the leftover files by itself.", "kalan dosyaları kendisi siler."));
        if (battery_low())
            gfx_text(F_BODY, 28, 216, C_RED, "%s", T("The battery is too low: plug in the charger first.", "Pil çok düşük: önce şarj aletini tak."));
        int x = hint(12, B_CIRCLE, T("Back", "Geri"));
        if (mb && !battery_low())
            hint(x, B_TRIANGLE, T("I have a copy, start", "Yedeğim var, başlat"));
        show();
    }
    return 0;
}

void page_fill(void)
{
    char path[240];
    Run r = {0};
    unsigned mb = free_mb();
    mb = mb > RESERVE_MB + 8 ? mb - RESERVE_MB : 0;
    if (mb / (FILE_CHUNKS / 4) >= MAX_FILES)
        mb = MAX_FILES * (FILE_CHUNKS / 4);
    if (!confirm(mb))
        return;
    r.chunks = mb * 4;
    int going = 1, files = 0;
    note("fill: %u MB", mb);
    scePowerLock(0);
    for (r.reading = 0; r.reading < 2 && going && !r.error && (r.reading || !r.bad); r.reading += going && !r.error && (r.reading || !r.bad)) /* one reading only, with or without wrong blocks */ {
        SceUID f = -1;
        for (r.at = 0; r.at < r.chunks && going && !r.error; r.at++) {
            int i = r.at / FILE_CHUNKS, k = r.at % FILE_CHUNKS;
            if (!(r.at & 7) && !(going = step(&r) && !(r.low = battery_low())))
                break;
            if (!k) {
                if (f >= 0)
                    sceIoClose(f);
                f = -1;
                if (!r.reading && !first_chunks(&r, files))
                    break;
                file_name(path, sizeof path, i);
                f = sceIoOpen(path, r.reading ? PSP_O_RDONLY : PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
                if (f < 0) {
                    r.error = f;
                    break;
                }
                if (!r.reading)
                    files = i + 1;
            }
            if (!r.reading)
                for (unsigned s = seed(r.at), j = 0; j < CHUNK / 4; j++)
                    buf[j] = word(s, j);
#if defined FAULT && defined FAKE_FILL /* a card that is really 10 MB */
            if (!r.reading && r.at >= 40)
                for (unsigned s = seed(r.at - 40), j = 0; j < CHUNK / 4; j++)
                    buf[j] = word(s, j);
#endif
#ifdef FAULT_READ /* a fault that only the reading finds */
            if (!r.reading && r.at == 50)
                buf[7] ^= 1;
#endif
            unsigned t = sceKernelGetSystemTimeLow();
            int n = r.reading ? sceIoRead(f, buf, CHUNK) : sceIoWrite(f, buf, CHUNK);
            r.us[r.reading] += sceKernelGetSystemTimeLow() - t;
            r.done[r.reading]++;
            if (n != CHUNK)
                r.error = n < 0 ? n : -1;
            else if (r.reading && !right(r.at))
                wrong(&r, r.at);
        }
        if (f >= 0) {
            int e = sceIoClose(f);
            if (e < 0 && !r.error)
                r.error = e;
        }
        if (!r.reading && going && !r.error && !r.bad)
            first_chunks(&r, files);
    }
    header(T("Full capacity", "Tam kapasite"));
    gfx_center(F_BODY, 240, 120, C_TEXT, "%s", T("Deleting the test files...", "Test dosyaları siliniyor..."));
    show();
    fill_clean();
    scePowerUnlock(0);
    note("fill: at %u of %u MB of %s, %u bad blocks, first at %u MB, error %08x%s%s", r.at / 4, mb, r.reading ? "reading" : "writing", r.bad, r.first_bad / 4, r.error,
         going ? "" : "; STOPPED", r.low ? " (battery low)" : "");
    if (fault_stays(TEST_CARD, 2, r.bad || r.error ? FAULTY : going ? GOOD : UNFINISHED))
        ;
    else if (r.bad)
        finish(TEST_CARD, FAULTY, "%s", T("data was lost: fake or faulty card", "veri kayboldu: sahte ya da bozuk kart"));
    else if (r.error)
        finish(TEST_CARD, FAULTY, T("card error %08x at %u MB", "kart hatası %08x (%u MB)"), r.error, r.at / 4);
    else if (!going)
        finish(TEST_CARD, UNFINISHED, "%s", r.low ? T("full test stopped: battery low", "tam test durdu: pil düşük") : T("full test stopped", "tam test durduruldu"));
    else
        finish(TEST_CARD, GOOD, T("full test: %u MB without errors", "tam test: %u MB, hata yok"), mb);
    if (result[TEST_CARD].state == FAULTY)
        advise(TEST_CARD, T("Do not trust this card. Copy what still opens to a PC.", "Bu karta güvenme. Hâlâ açılan dosyaları PC'ye kopyala."), T("Replace it with a card from a known seller.", "Güvenilir bir satıcıdan alınmış kartla değiştir."));
    while (!quit && !(pressed() & (PSP_CTRL_CIRCLE | PSP_CTRL_CROSS))) {
        header(T("Full capacity", "Tam kapasite"));
        gfx_panel(30, 70, 420, 110, 10, C_PANEL, state_color(result[TEST_CARD].state));
        gfx_center(F_BIG, 240, 86, state_color(result[TEST_CARD].state), "%s", state_name(result[TEST_CARD].state));
        gfx_center(F_BODY, 240, 118, C_TEXT, "%s", result[TEST_CARD].detail);
        gfx_center(F_SMALL, 240, 146, C_DIM, "%s", T("The test files were deleted.", "Test dosyaları silindi."));
        hint(12, B_CIRCLE, T("Back", "Geri"));
        show();
    }
}
