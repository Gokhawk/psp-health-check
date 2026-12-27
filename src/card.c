/* Writes a file of its own to the memory card, reads it back twice, then small pieces in a random order, and deletes it. No other file is opened. */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <psppower.h>
#include <stdio.h>
#include "app.h"

enum { CHUNK = 256 * 1024, TOTAL = 32 << 20, SMALL = 4096, SMALLS = 512, MIDDLE = 65536, MIDDLES = 128 };
static unsigned buf[CHUNK / 4] __attribute__((aligned(64)));

static unsigned word(unsigned i) { return (i ^ i >> 15) * 2654435761u + 12345; }

static unsigned speed(unsigned ms) { return ms ? (unsigned)((unsigned long long)TOTAL * 10000 / ms >> 20) : 0; } /* tenths of MB/s */

typedef struct { int phase; unsigned done, ms[3], slowest, wrong[4]; int error; unsigned small_us, small_worst, middle_us; } Run; /* us: all reads of a size together */

static void draw(const Run *r, int over)
{
    const char *name[] = {T("Write", "Yazma"), T("Read", "Okuma"), T("Read again", "Tekrar okuma"), T("Random read", "Rastgele okuma")};
    header(T("Memory card", "Hafıza kartı"));
    for (int i = 0; i < 4; i++) {
        int y = 38 + i * 41, on = !over && r->phase == i;
        gfx_panel(12, y, 456, 37, 8, C_PANEL, on ? C_ACCENT : C_LINE);
        gfx_disc(32, y + 18, 6, r->wrong[i] || (r->error && r->phase == i) ? C_RED : r->phase > i ? C_GREEN : on ? C_ACCENT : C_DIM);
        gfx_text(F_BOLD, 50, y + 10, C_TEXT, "%s", name[i]);
        if (on)
            gfx_bar(220, y + 15, 230, 6, r->done >> 10, TOTAL >> 10, C_ACCENT);
        else if (i == 3 && r->phase > i && r->middle_us) {
            unsigned a = r->small_us / SMALLS / 10, w = r->small_worst / 100, v = (unsigned)((unsigned long long)MIDDLE * MIDDLES * 10000000 / r->middle_us >> 20);
            const char *d = T(".", ",");
            gfx_right(F_BODY, 450, y + 3, C_TEXT, T("4 KB: %u%s%02u ms, slowest %u%s%u ms", "4 KB: %u%s%02u ms, en yavaş %u%s%u ms"), a / 100, d, a % 100, w / 10, d, w % 10);
            gfx_right(F_BODY, 450, y + 18, C_TEXT, "64 KB: %u%s%u MB/s", v / 10, d, v % 10);
        } else if (i < 3 && r->phase > i && r->ms[i]) {
            unsigned v = speed(r->ms[i]);
            gfx_right(F_BOLD, 450, y + 10, C_TEXT, "%u%s%u MB/s", v / 10, T(".", ","), v % 10);
        }
    }
}

static int step(Run *r) /* 0: stop */
{
    draw(r, 0);
    gfx_text(F_BODY, 16, 206, C_AMBER, "%s", T("Do not remove the card and do not switch the PSP off.", "Kartı çıkarma ve PSP'yi kapatma."));
    hint(12, B_CIRCLE, T("Stop (hold)", "Durdur (basılı tut)"));
    show();
    pressed();
    return !quit && !(pad.Buttons & PSP_CTRL_CIRCLE);
}

/* small pieces from places all over the file, as games read them; 0: stopped */
static int random_reads(Run *r, SceUID f)
{
    unsigned x = 2463534242u;
    for (int i = 0; i < SMALLS + MIDDLES && !r->error; i++) {
        int bytes = i < SMALLS ? SMALL : MIDDLE;
        r->done = (unsigned)((unsigned long long)TOTAL * i / (SMALLS + MIDDLES));
        if (!(i & 15) && !step(r))
            return 0;
        x ^= x << 13, x ^= x >> 17, x ^= x << 5;
        unsigned at = x % (TOTAL / bytes) * bytes, t = sceKernelGetSystemTimeLow();
        int e = sceIoLseek32(f, at, PSP_SEEK_SET), n = e < 0 ? e : sceIoRead(f, buf, bytes);
        t = sceKernelGetSystemTimeLow() - t;
        if (n != bytes)
            r->error = n < 0 ? n : -1;
        if (i < SMALLS) {
            r->small_us += t;
            if (t > r->small_worst)
                r->small_worst = t;
        } else
            r->middle_us += t;
#ifdef FAULT
        if (i == 5)
            buf[9] ^= 4;
#endif
        for (int k = 0; !r->error && k < bytes / 4; k++)
            r->wrong[3] += buf[k] != word(at / 4 + k);
    }
    return 1;
}

void page_card(void)
{
    char path[240];
    Run r = {0};
    int going = 1;
    snprintf(path, sizeof path, "%shealth-test.tmp", folder);
    while (!quit) { /* nothing is written before the user says so */
        unsigned p = pressed();
        if (p & PSP_CTRL_CIRCLE)
            return;
        if (p & PSP_CTRL_CROSS)
            break;
        if (p & PSP_CTRL_SQUARE) {
            page_fill();
            continue;
        }
        header(T("Memory card", "Hafıza kartı"));
        gfx_panel(12, 46, 456, 150, 8, C_PANEL, C_LINE);
        gfx_text(F_BOLD, 28, 60, C_TEXT, "%s", T("Write and read test", "Yazma ve okuma testi"));
        gfx_text(F_BODY, 28, 86, C_TEXT, "%s", T("Writes a 32 MB file of its own, reads it in order and in small pieces, deletes it.", "32 MB'lık kendi dosyasını yazar, sırayla ve küçük parçalarla okur, siler."));
        gfx_text(F_BODY, 28, 106, C_TEXT, "%s", T("Your games, saves and other files are not opened.", "Oyunlarına, kayıtlarına ve öteki dosyalarına dokunmaz."));
        gfx_text(F_BODY, 28, 136, C_AMBER, "%s", T("Do not remove the card and do not switch the PSP off meanwhile.", "Bu sırada kartı çıkarma ve PSP'yi kapatma."));
        gfx_text(F_SMALL, 28, 164, C_DIM, "%s", T("A sample of the card. The full capacity test finds counterfeit cards.", "Kartın bir örneğine bakar. Sahte kartları tam kapasite testi bulur."));
        hint(hint(hint(12, B_CROSS, T("Start", "Başlat")), B_SQUARE, T("Full capacity", "Tam kapasite")), B_CIRCLE, T("Back", "Geri"));
        show();
    }
    if (quit)
        return;
    scePowerLock(0); /* no sleep in the middle of a write */
    for (r.phase = 0; r.phase < 4 && going && !r.error; r.phase += going && !r.error) {
        SceUID f = sceIoOpen(path, r.phase ? PSP_O_RDONLY : PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
        if (f < 0) {
            r.error = f;
            break;
        }
        if (r.phase == 3)
            going = random_reads(&r, f);
        for (r.done = 0; r.phase < 3 && r.done < TOTAL && going && !r.error; r.done += CHUNK) {
            if (!(r.done & 0xfffff) && !(going = step(&r)))
                break;
            if (!r.phase)
                for (unsigned i = 0; i < CHUNK / 4; i++)
                    buf[i] = word(r.done / 4 + i);
            unsigned t = sceKernelGetSystemTimeLow();
            int n = r.phase ? sceIoRead(f, buf, CHUNK) : sceIoWrite(f, buf, CHUNK);
            t = sceKernelGetSystemTimeLow() - t;
            r.ms[r.phase] += t / 1000;
            if (t > r.slowest)
                r.slowest = t;
            if (n != CHUNK)
                r.error = n < 0 ? n : -1;
#ifdef FAULT
            if (r.phase == 2 && !r.done)
                buf[5] ^= 1;
#endif
            for (unsigned i = 0; r.phase && !r.error && i < CHUNK / 4; i++)
                r.wrong[r.phase] += buf[i] != word(r.done / 4 + i);
        }
        int e = sceIoClose(f);
        if (e < 0 && !r.error)
            r.error = e;
    }
    unsigned wrong = r.wrong[1] + r.wrong[2] + r.wrong[3];
    int gone = sceIoRemove(path);
    scePowerUnlock(0);
    note("card: %u MB, write %u ms, read %u and %u ms, slowest 256 KB %u us, %u wrong words, error %08x in step %d, removed %08x%s", TOTAL >> 20, r.ms[0], r.ms[1],
         r.ms[2], r.slowest, wrong, r.error, r.phase, gone, going ? "" : "; STOPPED");
    note("card, random reads: %d of 4 KB %u us on average, slowest %u us; %d of 64 KB %u us on average", SMALLS, r.small_us / SMALLS, r.small_worst, MIDDLES, r.middle_us / MIDDLES);
    State s = wrong || (r.error && r.phase) ? FAULTY : r.error || !going ? UNFINISHED : GOOD;
    if (fault_stays(TEST_CARD, 1, s))
        ;
    else if (wrong)
        finish(TEST_CARD, FAULTY, T("wrong words read: %u", "%u hatalı veri okundu"), wrong);
    else if (r.error)
        finish(TEST_CARD, r.phase ? FAULTY : UNFINISHED, r.phase ? T("read error %08x", "okuma hatası %08x") : T("could not write (card full or locked?) %08x", "yazılamadı (kart dolu ya da kilitli mi?) %08x"), r.error);
    else if (!going)
        finish(TEST_CARD, UNFINISHED, "%s", T("stopped", "durduruldu"));
    else {
        unsigned rd = speed(r.ms[1]), wr = speed(r.ms[0]);
        const char *dot = T(".", ",");
        finish(TEST_CARD, GOOD, T("no errors, %u%s%u read, %u%s%u write (MB/s)", "hata yok, %u%s%u okuma, %u%s%u yazma (MB/s)"), rd / 10, dot, rd % 10, wr / 10, dot, wr % 10);
        if (rd < 50)
            advise(TEST_CARD, T("No errors, but a slow card: loading takes longer.", "Hata yok ama kart yavaş: yüklemeler uzun sürer."), T("Another card or a single slot adapter may be faster.", "Başka bir kart ya da tek yuvalı adaptör daha hızlı olabilir."));
    }
    if (result[TEST_CARD].state == FAULTY)
        advise(TEST_CARD, T("Copy your saves to a PC first, then try another card.", "Önce kayıtlarını PC'ye kopyala, sonra başka bir kart dene."), T("Clean the contacts of the card and of the adapter.", "Kartın ve adaptörün temas yerlerini temizle."));
    while (!quit && !(pressed() & (PSP_CTRL_CIRCLE | PSP_CTRL_CROSS))) {
        draw(&r, 1);
        gfx_text(F_BOLD, 16, 202, state_color(result[TEST_CARD].state), "%s", state_name(result[TEST_CARD].state));
        gfx_text(F_SMALL, 16, 220, C_DIM, "%s", result[TEST_CARD].detail);
        hint(12, B_CIRCLE, T("Back", "Geri"));
        show();
    }
}
