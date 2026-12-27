/* Reads 48 places spread over the whole disc, twice, and compares checksums. Nothing of the disc is kept or written anywhere. */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspumd.h>
#include <string.h>
#include "app.h"

enum { SPOTS = 48, SECTOR = 2048, HEAD = 32 * 1024, SPOT = 256 * 1024 };
static unsigned char buf[SPOT] __attribute__((aligned(64)));

typedef struct { int pass, spot, errors, differ, first_error; unsigned long long us; unsigned bytes, seek_us; } Run;

static int read_at(unsigned sector, unsigned size, Run *r) /* 0 or an error */
{
    char path[64];
    snprintf(path, sizeof path, "disc0:/sce_lbn0x%X_size0x%X", sector, size);
    SceUID f = sceIoOpen(path, PSP_O_RDONLY, 0777);
    if (f < 0)
        return f;
    unsigned head = size > HEAD ? HEAD : size, t0 = sceKernelGetSystemTimeLow();
    int n = sceIoRead(f, buf, head); /* the way of the lens is in here, the speed is taken after it */
    unsigned t1 = sceKernelGetSystemTimeLow();
    int e = n == (int)head ? 0 : n < 0 ? n : -1;
    if (!e && size > head) {
        n = sceIoRead(f, buf + head, size - head);
        e = n == (int)(size - head) ? 0 : n < 0 ? n : -1;
        if (!e && r) {
            r->us += sceKernelGetSystemTimeLow() - t1;
            r->bytes += size - head;
            r->seek_us += t1 - t0;
        }
    }
    sceIoClose(f);
    return e;
}

static unsigned checksum(void)
{
    const unsigned *w = (const unsigned *)(const void *)buf;
    unsigned h = 2166136261u;
    for (unsigned i = 0; i < SPOT / 4; i++)
        h = (h ^ w[i]) * 16777619u, h ^= h >> 15;
    return h;
}

static unsigned speed(const Run *r) { return r->us ? (unsigned)((unsigned long long)r->bytes * 100000000 / r->us >> 20) : 0; } /* hundredths of MB/s */

static void draw(const Run *r, const unsigned char *state)
{
    header(T("UMD drive", "UMD sürücüsü"));
    gfx_panel(12, 42, 456, 110, 8, C_PANEL, C_LINE);
    gfx_text(F_BOLD, 28, 52, C_TEXT, "%s", T("Places on the disc, from the inside to the outside", "Diskteki yerler, içten dışa doğru"));
    for (int i = 0; i < SPOTS; i++)
        gfx_round(28 + i % 24 * 18, 78 + i / 24 * 34, 14, 26, 3, state[i] == 0 ? C_PANEL2 : state[i] == 1 ? C_ACCENT : state[i] == 2 ? C_GREEN : C_RED);
    gfx_text(F_BODY, 16, 162, C_TEXT, T("Pass %d of 2", "%d. tur (toplam 2)"), r->pass > 1 ? 2 : r->pass + 1);
    gfx_text(F_BODY, 16, 182, r->errors + r->differ ? C_RED : C_TEXT, T("Read errors: %d   Different on the second read: %d", "Okuma hatası: %d   İkinci okumada farklı: %d"), r->errors, r->differ);
    if (r->us)
        gfx_text(F_BODY, 16, 202, C_TEXT, T("Speed: %u%s%02u MB/s  (format maximum 1.37)", "Hız: %u%s%02u MB/s  (biçimin üst sınırı 1,37)"), speed(r) / 100, T(".", ","), speed(r) % 100);
}

/* waits for a drive state with the page alive; 1: reached, 0: too long, -1: the user left */
static int wait_drive(int bits, unsigned ms, const char *what)
{
    for (unsigned start = now_ms(); !quit;) {
        if (sceUmdGetDriveStat() & bits)
            return 1;
        if (now_ms() - start > ms)
            return 0;
        if (pressed() & PSP_CTRL_CIRCLE)
            return -1;
        header(T("UMD drive", "UMD sürücüsü"));
        gfx_center(F_BODY, 240, 120, C_TEXT, "%s", what);
        hint(12, B_CIRCLE, T("Back", "Geri"));
        show();
    }
    return -1;
}

void page_umd(void)
{
    unsigned char state[SPOTS] = {0};
    unsigned sum[SPOTS] = {0}, sectors = 0;
    Run r = {0};
    while (!quit) {
        unsigned p = pressed();
        int disc = model->umd && sceUmdCheckMedium() > 0;
        if (p & PSP_CTRL_CIRCLE)
            return;
        if (p & PSP_CTRL_CROSS && disc)
            break;
        if (p & PSP_CTRL_SQUARE)
            page_info(TEST_UMD);
        header(T("UMD drive", "UMD sürücüsü"));
        gfx_panel(12, 46, 456, 150, 8, C_PANEL, C_LINE);
        gfx_text(F_BOLD, 28, 60, C_TEXT, "%s", T("Disc reading test", "Disk okuma testi"));
        gfx_text(F_BODY, 28, 86, C_TEXT, "%s", T("Reads 48 places of the disc twice and compares them.", "Diskin 48 yerini iki kez okuyup karşılaştırır."));
        gfx_text(F_BODY, 28, 106, C_TEXT, "%s", T("Nothing of the disc is saved.", "Diskten hiçbir şey kaydedilmez."));
        gfx_text(F_BODY, 28, 126, C_DIM, "%s", T("Use a clean game disc without scratches. It takes about a minute.", "Temiz ve çiziksiz bir oyun diski kullan. Yaklaşık 1 dakika sürer."));
        gfx_text(F_BOLD, 28, 160, disc ? C_GREEN : model->umd ? C_AMBER : C_DIM, "%s", !model->umd ? T("This model has no UMD drive.", "Bu modelde UMD sürücüsü yok.") : disc ? T("Disc found", "Disk bulundu") : T("Put in a disc and close the lid.", "Bir disk tak ve kapağı kapat."));
        if (disc)
            hint(hint(hint(12, B_CROSS, T("Start", "Başlat")), B_CIRCLE, T("Back", "Geri")), B_SQUARE, T("Good to know", "Bilgi"));
        else
            hint(hint(12, B_CIRCLE, T("Back", "Geri")), B_SQUARE, T("Good to know", "Bilgi"));
        show();
    }
    if (quit)
        return;
    int on = sceUmdActivate(1, "disc0:");
    int ready = on < 0 ? 0 : wait_drive(PSP_UMD_READY, 30000, T("Starting the disc...", "Disk başlatılıyor..."));
    int e = 0, going = ready > 0;
    if (going && !(e = read_at(16, SECTOR, NULL)) && !memcmp(buf + 1, "CD001", 5)) /* the volume descriptor tells the size */
        sectors = buf[80] | buf[81] << 8 | buf[82] << 16 | (unsigned)buf[83] << 24;
    note("umd: activate %08x, ready %d, drive %08x, first read %08x, %u sectors", on, ready, sceUmdGetDriveStat(), e, sectors);
    going = going && sectors > SPOTS * (SPOT / SECTOR) && sectors < 1 << 20;
    int usable = going;
    for (r.pass = 0; r.pass < 2 && going; r.pass += going)
        for (int i = 0; i < SPOTS && going; i++) {
            r.spot = r.pass ? SPOTS - 1 - i : i; /* backwards the second time: nothing comes out of a buffer */
            draw(&r, state);
            hint(12, B_CIRCLE, T("Stop (hold)", "Durdur (basılı tut)"));
            show();
            pressed();
            if (quit || pad.Buttons & PSP_CTRL_CIRCLE) {
                going = 0;
                break;
            }
            unsigned at = (unsigned)((unsigned long long)(sectors - SPOT / SECTOR) * r.spot / (SPOTS - 1));
            int bad = read_at(at, SPOT, &r);
#ifdef FAULT
            if (r.pass && r.spot == 9)
                buf[77] ^= 4;
            if (!r.pass && r.spot == 30)
                bad = 0x80010005;
#endif
            if (bad) {
                if (!r.errors++)
                    r.first_error = bad;
                state[r.spot] = 3;
                note("umd: sector %u, pass %d, error %08x", at, r.pass + 1, bad);
                continue;
            }
            unsigned h = checksum();
            if (!r.pass)
                sum[r.spot] = h, state[r.spot] = 1;
            else if (state[r.spot] == 1) {
                r.differ += h != sum[r.spot];
                state[r.spot] = h == sum[r.spot] ? 2 : 3;
            }
        }
    if (on >= 0)
        sceUmdDeactivate(1, "disc0:");
    if (ready < 0 || quit)
        return;
    note("umd: %d errors (first %08x), %d different, %u.%02u MB/s, average seek %u us%s", r.errors, r.first_error, r.differ, speed(&r) / 100, speed(&r) % 100,
         r.bytes ? r.seek_us / (r.bytes / (SPOT - HEAD)) : 0, usable && !going ? "; STOPPED" : "");
    if (!usable) {
        int dead = on >= 0 && !ready;
        finish(TEST_UMD, dead ? FAULTY : UNFINISHED, dead ? T("the drive cannot start the disc", "sürücü diski başlatamadı") : T("disc cannot be tested (%08x)", "bu disk test edilemedi (%08x)"), e ? e : on);
    } else if (r.errors || r.differ)
        finish(TEST_UMD, FAULTY, T("%d read errors, %d different", "%d okuma hatası, %d farklı okuma"), r.errors, r.differ);
    else if (!going)
        finish(TEST_UMD, UNFINISHED, "%s", T("stopped", "durduruldu"));
    else
        finish(TEST_UMD, GOOD, T("no errors, %u%s%02u MB/s", "hata yok, %u%s%02u MB/s"), speed(&r) / 100, T(".", ","), speed(&r) % 100);
    if (result[TEST_UMD].state == FAULTY)
        advise(TEST_UMD, T("Try a second disc: if it is clean, the first disc is the problem.", "İkinci bir disk dene: orada temizse sorun ilk disktedir."), T("If every disc fails, the lens is dirty or worn.", "Bütün disklerde varsa mercek kirli ya da yıpranmıştır."));
    while (!quit && !(pressed() & (PSP_CTRL_CIRCLE | PSP_CTRL_CROSS))) {
        draw(&r, state);
        gfx_text(F_BOLD, 16, 224, state_color(result[TEST_UMD].state), "%s: %s", state_name(result[TEST_UMD].state), result[TEST_UMD].detail);
        hint(12, B_CIRCLE, T("Back", "Geri"));
        show();
    }
}
