/* CPU (integer, FPU, VFPU), main memory and video memory */
#include <pspkernel.h>
#include <psppower.h>
#include "app.h"
#include "calc.h"
#include "expect.h"

enum { CPU_MS = 60000 };

/* a rotation multiplied with itself 200000 times. The VFPU rounds in its own way, so there is no value from a PC:
   every round is compared with the first one */
static __attribute__((noinline)) unsigned calc_vfpu(void)
{
    static float m[16] __attribute__((aligned(16))) = {0.8f, 0.6f, 0, 0, -0.6f, 0.8f, 0, 0, 0, 0, 0.28f, 0.96f, 0, 0, -0.96f, 0.28f};
    static float o[16] __attribute__((aligned(16)));
    unsigned s = 0, u;
    __asm__ volatile("lv.q C000, 0(%0)\nlv.q C010, 16(%0)\nlv.q C020, 32(%0)\nlv.q C030, 48(%0)\nvmidt.q M100\n" ::"r"(m) : "memory");
    for (int i = 0; i < 200000; i++)
        __asm__ volatile("vmmul.q M200, M100, M000\nvmmov.q M100, M200\n");
    __asm__ volatile("sv.q C100, 0(%0)\nsv.q C110, 16(%0)\nsv.q C120, 32(%0)\nsv.q C130, 48(%0)\n" ::"r"(o) : "memory");
    for (int i = 0; i < 16; i++) {
        memcpy(&u, &o[i], 4);
        s = (s << 5 | s >> 27) ^ u;
    }
    return s;
}

static unsigned pattern(int k, unsigned i)
{
    switch (k) {
    case 0: return 0x55555555u;
    case 1: return 0xaaaaaaaau;
    case 2: return i * 2654435761u;
    default: return ~(i * 2654435761u);
    }
}

/* writes one pattern and reads it back; returns the number of wrong words */
static unsigned check_memory(unsigned *p, unsigned words, int k, unsigned *where)
{
    unsigned bad = 0;
    for (unsigned i = 0; i < words; i++)
        p[i] = pattern(k, i);
#ifdef FAULT /* proves that one wrong bit is found */
    if (k == 2)
        p[words / 2] ^= 0x100;
#endif
    sceKernelDcacheWritebackInvalidateAll(); /* read the memory, not the cache */
    for (unsigned i = 0; i < words; i++)
        if (p[i] != pattern(k, i) && !bad++)
            *where = (unsigned)&p[i];
    return bad;
}

typedef struct { int phase, part, all, rounds, clock; unsigned bad[3], mb; } Run;

static void line(int i, const Run *r, const char *name, const char *what, int ran)
{
    int y = 46 + i * 50, on = r->phase == i, over = r->phase > i && ran;
    unsigned c = r->bad[i] ? C_RED : over ? C_GREEN : on ? C_ACCENT : C_DIM;
    gfx_panel(12, y, 456, 44, 8, C_PANEL, on ? C_ACCENT : C_LINE);
    gfx_disc(32, y + 22, 6, c);
    gfx_text(F_BOLD, 50, y + 6, C_TEXT, "%s", name);
    gfx_text(F_SMALL, 50, y + 24, C_DIM, "%s", what);
    if (on)
        gfx_bar(270, y + 14, 180, 6, r->part, r->all, C_ACCENT);
    if (r->bad[i])
        gfx_right(F_BOLD, 450, y + (on ? 24 : 14), C_RED, T("errors: %u", "%u hata"), r->bad[i]);
    else if (over)
        gfx_right(F_BOLD, 450, y + 14, C_GREEN, "%s", T("no errors", "hata yok"));
}

static void draw(const Run *r, int stopped)
{
    char s[80];
    header(T("CPU and memory", "İşlemci ve bellek"));
    snprintf(s, sizeof s, T("integer, FPU and VFPU at %d MHz, round %d", "tam sayı, FPU ve VFPU, %d MHz, tur %d"), r->clock, r->rounds);
    line(0, r, T("Processor", "İşlemci"), s, r->rounds > 0);
    snprintf(s, sizeof s, T("%u MB, 4 patterns", "%u MB, 4 desen"), r->mb);
    line(1, r, T("Main memory", "Ana bellek"), r->mb ? s : T("4 patterns", "4 desen"), r->mb > 0);
    line(2, r, T("Video memory", "Görüntü belleği"), T("4 patterns", "4 desen"), !stopped);
}

static int running(const Run *r) /* 0: the user wants to stop */
{
    draw(r, 0);
    hint(12, B_CIRCLE, T("Stop (hold)", "Durdur (basılı tut)"));
    show();
    pressed();
    return !quit && !(pad.Buttons & PSP_CTRL_CIRCLE);
}

void page_stress(void)
{
    Run r = {.all = CPU_MS, .clock = scePowerGetCpuClockFrequencyInt()};
    int going = 1, lowest = 0, hottest = 0, ram = 0;
    unsigned first = calc_vfpu(), start = now_ms(), where = 0;
    Battery b0 = battery_read();
    note("stress: clock %d MHz, bus %d MHz, vfpu %08x", r.clock, scePowerGetBusClockFrequencyInt(), first);
    battery_note("before load");
    while ((going = running(&r)) && r.part < CPU_MS) {
        r.bad[0] += calc_int() != EXPECT_INT;
        r.bad[0] += calc_float() != EXPECT_FLOAT;
        r.bad[0] += calc_vfpu() != first;
#ifdef FAULT
        r.bad[0] += r.rounds == 3;
#endif
        r.rounds++;
        Battery b = battery_read();
        if (b.mv > 0 && (!lowest || b.mv < lowest)) lowest = b.mv;
        if (b.celsius > hottest) hottest = b.celsius;
        r.part = now_ms() - start;
    }
    note("cpu: %d rounds, %u wrong; battery before %d mV %d C, lowest %d mV, highest %d C%s", r.rounds, r.bad[0], b0.mv, b0.celsius, lowest, hottest, going ? "" : "; STOPPED");

    if (going) {
        enum { STEP = 2 << 20 };
        unsigned size = (sceKernelMaxFreeMemSize() - 256 * 1024) & ~0xffffu;
        SceUID id = sceKernelAllocPartitionMemory(PSP_MEMORY_PARTITION_USER, "memory test", PSP_SMEM_Low, size, NULL);
        if (id >= 0) {
            unsigned *p = sceKernelGetBlockHeadAddr(id);
            r.phase = 1, r.mb = size >> 20, r.all = 4 * (size >> 10);
            for (int k = 0; k < 4 && going; k++)
                for (unsigned o = 0; o < size && going; o += STEP) {
                    r.part = k * (size >> 10) + (o >> 10);
                    if ((going = running(&r)))
                        r.bad[1] += check_memory(p + o / 4, (size - o < STEP ? size - o : STEP) / 4, k, &where);
                }
            ram = going;
            sceKernelFreePartitionMemory(id);
        }
        note("ram: %u KB (%08x) in 4 patterns, %u wrong words, first at %08x%s", size >> 10, id, r.bad[1], where, going ? "" : "; STOPPED");
    }
    if (going) {
        const unsigned size = (2 << 20) - 2 * STRIDE * SCREEN_H * 4; /* what lies behind the two pictures on show */
        r.phase = 2, r.all = 4, where = 0;
        for (r.part = 0; r.part < 4 && going; r.part++)
            if ((going = running(&r)))
                r.bad[2] += check_memory(gfx_vram(2), size / 4, r.part, &where);
        note("vram: %u of 2048 KB in 4 patterns, %u wrong words, first at %08x%s", size >> 10, r.bad[2], where, going ? "" : "; STOPPED");
    }
    battery_note("after load");
    unsigned bad = r.bad[0] + r.bad[1] + r.bad[2];
    r.phase = 3;
    if (fault_stays(TEST_STRESS, 1, bad ? FAULTY : going && ram ? GOOD : UNFINISHED))
        ;
    else if (bad) {
        finish(TEST_STRESS, FAULTY, T("errors: %u", "%u hata"), bad);
        advise(TEST_STRESS, T("Switch the PSP off, let it cool down and run the test again.", "PSP'yi kapat, soğumasını bekle ve testi tekrarla."), T("If errors come back, the hardware is probably faulty.", "Hata yine çıkarsa donanım büyük olasılıkla arızalı."));
    } else if (!going || !ram)
        finish(TEST_STRESS, UNFINISHED, "%s", going ? T("main memory not tested", "ana bellek denenemedi") : T("stopped", "durduruldu"));
    else
        finish(TEST_STRESS, GOOD, T("%d rounds, %u MB, no errors", "%d tur, %u MB, hata yok"), r.rounds, r.mb);
    while (!quit && !(pressed() & (PSP_CTRL_CIRCLE | PSP_CTRL_CROSS))) {
        draw(&r, !going);
        gfx_text(F_BOLD, 16, 202, state_color(result[TEST_STRESS].state), "%s", state_name(result[TEST_STRESS].state));
        if (b0.mv > 0 && lowest)
            gfx_text(F_SMALL, 16, 220, C_DIM, T("Battery: %d mV before, %d mV lowest under load, %d °C at most", "Pil: önce %d mV, yükte en düşük %d mV, en çok %d °C"), b0.mv, lowest, hottest);
        hint(12, B_CIRCLE, T("Back", "Geri"));
        show();
    }
}
