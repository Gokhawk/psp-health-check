/* PSP Health Check: battery, CPU, memory, memory card, UMD, Wi-Fi, microphone, controls, screen and sound.
 * A user mode program. In its own folder it writes health.txt, battery.csv, language.txt, screen-NN.bmp (L + R + SELECT) and, during the card tests only, health-test.tmp and health-fill-*.tmp. */
#include <pspkernel.h>
#include <math.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <psppower.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "app.h"

PSP_MODULE_INFO("PSPHealthCheck", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(256);

int turkish;
volatile int quit;
char folder[200];
SceCtrlData pad;
Result result[TESTS];

/* ---- log ---- */
static void append(const char *s, int n)
{
    char path[240];
    snprintf(path, sizeof path, "%shealth.txt", folder);
    SceUID f = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_APPEND, 0777);
    if (f >= 0) {
        sceIoWrite(f, s, n);
        sceIoClose(f); /* closed every time: nothing is lost when the battery runs out */
    }
}

void note(const char *fmt, ...)
{
    char s[300];
    va_list v;
    va_start(v, fmt);
    int n = vsnprintf(s, sizeof s - 1, fmt, v);
    va_end(v);
    if (n > (int)sizeof s - 2)
        n = sizeof s - 2;
    s[n++] = '\n';
    append(s, n);
}

static const char *log_name[TESTS] = {"battery", "cpu and memory", "memory card", "umd drive", "wi-fi", "microphone", "controls", "screen", "sound"};
static const char *log_state[] = {"not run", "GOOD", "WORN", "PROBLEM", "unfinished", "not in this model", "CHECK"};

void finish(int test, State s, const char *fmt, ...)
{
    va_list v;
    va_start(v, fmt);
    vsnprintf(result[test].detail, sizeof result[test].detail, fmt, v);
    va_end(v);
    result[test].state = s;
    advise(test, "", "");
    note("RESULT %s: %s", log_name[test], log_state[s]);
}

/* Two tests write to one result: a fault that one of them found is not wiped out by the other, nor by a test that was stopped.
 * part: 1 or 2; true: the caller must leave the result as it is */
int fault_stays(int test, int part, State s)
{
    static unsigned char faults[TESTS];
    if (s == FAULTY)
        faults[test] |= part;
    else if (s != UNFINISHED)
        faults[test] &= ~part;
    if (s == FAULTY || !faults[test])
        return 0;
    note("%s: %s, but an earlier fault stays", log_name[test], log_state[s]);
    return 1;
}

void advise(int test, const char *first, const char *second)
{
    result[test].advice[0] = first;
    result[test].advice[1] = second;
}

/* ---- buttons, time ---- */
unsigned now_ms(void) /* 64 bits inside: a battery test may run for hours */
{
    return (unsigned)(sceKernelGetSystemTimeWide() / 1000);
}

unsigned pressed(void)
{
    static unsigned old = ~0u;
    sceCtrlPeekBufferPositive(&pad, 1);
#ifdef AUTO /* presses for tests in an emulator: {milliseconds, buttons}, ... */
    static const struct { unsigned ms, buttons; } script[] = {AUTO};
    static unsigned start;
    if (!start)
        start = now_ms();
    pad.Buttons = 0;
    for (unsigned i = 0; i < sizeof script / sizeof *script; i++)
        if (now_ms() - start >= script[i].ms && now_ms() - start < script[i].ms + (script[i].buttons == (PSP_CTRL_START | PSP_CTRL_SELECT) ? 1300 : 150))
            pad.Buttons |= script[i].buttons;
#endif
    unsigned now = pad.Buttons & 0xffff, down = now & ~old;
    old = now;
    return down;
}

/* L + R + SELECT: the picture on the screen goes to screen-NN.bmp in the program's folder */
static void save_picture(void)
{
    static unsigned char line[SCREEN_W * 3];
    static const unsigned char head[54] = {'B', 'M', 0x36, 0xfa, 5, 0, 0, 0, 0, 0, 54, 0, 0, 0, 40, 0, 0, 0, SCREEN_W & 255, SCREEN_W >> 8, 0, 0, SCREEN_H & 255, SCREEN_H >> 8, 0, 0, 1, 0, 24};
    static int held;
    int now = (pad.Buttons & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER | PSP_CTRL_SELECT)) == (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER | PSP_CTRL_SELECT), was = held;
    held = now;
    if (!now || was)
        return;
    char path[240];
    SceUID f = -1;
    for (int i = 1; i < 100 && f < 0; i++) {
        snprintf(path, sizeof path, "%sscreen-%02d.bmp", folder, i);
        f = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_EXCL, 0777);
    }
    if (f < 0)
        return;
    const unsigned *p = gfx_vram(gfx_back() ^ 1);
    sceIoWrite(f, head, sizeof head);
    for (int y = SCREEN_H - 1; y >= 0; y--) {
        for (int x = 0; x < SCREEN_W; x++) {
            unsigned c = p[y * STRIDE + x];
            line[x * 3] = c >> 16, line[x * 3 + 1] = c >> 8, line[x * 3 + 2] = c;
        }
        sceIoWrite(f, line, sizeof line);
    }
    sceIoClose(f);
}

/* ---- parts of every page ---- */
unsigned state_color(State s)
{
    static const unsigned c[] = {C_DIM, C_GREEN, C_AMBER, C_RED, C_AMBER, C_DIM, C_AMBER};
    return c[s];
}

const char *state_name(State s)
{
    switch (s) {
    case GOOD: return T("Good", "Sağlam");
    case WORN: return T("Worn", "Yıpranmış");
    case FAULTY: return T("Problem", "Sorunlu");
    case UNFINISHED: return T("Unfinished", "Yarım kaldı");
    case CHECK: return T("Check", "Kontrol et");
    case ABSENT: return T("Not built in", "Bu modelde yok");
    default: return T("Not run", "Bakılmadı");
    }
}

void header(const char *title)
{
    static Battery b;
    static unsigned last;
    if (!last || now_ms() - last > 1000)
        b = battery_read(), last = now_ms();
    gfx_background();
    gfx_round(12, 8, 4, 16, 2, C_ACCENT);
    gfx_text(F_BOLD, 24, 8, C_TEXT, "%s", title);
    if (b.present && b.percent >= 0) {
        unsigned c = b.percent > 20 ? C_GREEN : C_RED;
        gfx_panel(440, 9, 25, 13, 3, RGB(20, 26, 44), C_DIM);
        gfx_rect(465, 13, 2, 5, C_DIM);
        gfx_rect(442, 11, 21 * b.percent / 100, 9, c);
        gfx_right(F_BODY, 434, 8, C_DIM, T("%d%%", "%%%d"), b.percent);
    }
    gfx_rect(12, 30, 456, 1, C_LINE);
}

int hint(int x, int button, const char *what)
{
    if (button >= 0)
        x = gfx_button(button, x, 247) + 5;
    return gfx_text(F_BODY, x, 247, C_DIM, "%s", what) + 18;
}

void show(void) { show_around(0, 0); }

void show_around(int top, int bottom)
{
    static int said;
    int e = gfx_show_around(top, bottom);
    if (e < 0 && said++ < 5)
        note("display error %08x", e);
    battery_sample();
    save_picture();
    if (!battery_empty(3500)) /* nearly empty: the PSP may go to sleep by itself */
        scePowerTick(PSP_POWER_TICK_ALL); /* stays awake, the display stays bright */
}

int ask(const char *title, const char *question, const char *more)
{
    while (!quit) {
        unsigned p = pressed();
        if (p & PSP_CTRL_CROSS)
            return 1;
        if (p & PSP_CTRL_TRIANGLE)
            return 0;
        header(title);
        gfx_panel(60, 78, 360, 100, 10, C_PANEL, C_LINE);
        gfx_center(F_BOLD, 240, 98, C_TEXT, "%s", question);
        gfx_center(F_BODY, 240, 122, C_DIM, "%s", more);
        int x = 120;
        x = gfx_text(F_BODY, gfx_button(B_CROSS, x, 148) + 6, 148, C_GREEN, "%s", T("Yes, clean", "Evet, temiz")) + 30;
        gfx_text(F_BODY, gfx_button(B_TRIANGLE, x, 148) + 6, 148, C_AMBER, "%s", T("No, a problem", "Hayır, sorun var"));
        show();
    }
    return -1;
}

/* ---- pictures of the menu, 28 x 28 ---- */
static void icon(int test, int x, int y, unsigned c)
{
    switch (test) {
    case TEST_BATTERY:
        gfx_panel(x, y + 6, 25, 16, 4, C_PANEL, c);
        gfx_rect(x + 25, y + 11, 3, 6, c);
        gfx_rect(x + 4, y + 10, 5, 8, c);
        gfx_rect(x + 11, y + 10, 5, 8, c);
        break;
    case TEST_STRESS:
        for (int i = 0; i < 3; i++) {
            gfx_rect(x + 8 + i * 5, y + 1, 2, 26, c);
            gfx_rect(x + 1, y + 8 + i * 5, 26, 2, c);
        }
        gfx_panel(x + 4, y + 4, 20, 20, 4, C_PANEL, c);
        gfx_round(x + 10, y + 10, 8, 8, 2, c);
        break;
    case TEST_CARD:
        gfx_panel(x + 5, y + 1, 18, 26, 4, C_PANEL, c);
        for (int i = 0; i < 3; i++)
            gfx_rect(x + 9 + i * 4, y + 5, 2, 6, c);
        gfx_rect(x + 9, y + 20, 10, 2, c);
        break;
    case TEST_UMD:
        gfx_ring(x + 14, y + 14, 12, 1.8f, c);
        gfx_ring(x + 14, y + 14, 4, 1.8f, c);
        break;
    case TEST_WIFI:
        for (int i = 0; i < 4; i++)
            gfx_round(x + 2 + i * 6, y + 19 - i * 5, 4, 6 + i * 5, 1, c);
        break;
    case TEST_MIC:
        gfx_round(x + 10, y + 1, 8, 15, 4, c);
        gfx_line(x + 6, y + 12, x + 8, y + 18, 1.8f, c);
        gfx_line(x + 8, y + 18, x + 20, y + 18, 1.8f, c);
        gfx_line(x + 20, y + 18, x + 22, y + 12, 1.8f, c);
        gfx_rect(x + 13, y + 18, 2, 6, c);
        gfx_rect(x + 9, y + 24, 10, 2, c);
        break;
    case TEST_CONTROLS:
        gfx_panel(x, y + 5, 28, 18, 8, C_PANEL, c);
        gfx_rect(x + 5, y + 13, 8, 2, c);
        gfx_rect(x + 8, y + 10, 2, 8, c);
        gfx_disc(x + 18.5f, y + 16, 2, c);
        gfx_disc(x + 22, y + 12, 2, c);
        break;
    case TEST_SCREEN:
        gfx_panel(x, y + 3, 28, 18, 3, C_PANEL, c);
        gfx_line(x + 5, y + 16, x + 11, y + 8, 1.5f, c);
        gfx_rect(x + 8, y + 24, 12, 2, c);
        break;
    default:
        gfx_rect(x + 2, y + 10, 5, 8, c);
        for (int i = 0; i < 7; i++)
            gfx_rect(x + 7 + i, y + 9 - i, 1, 10 + 2 * i, c);
        gfx_line(x + 18, y + 11, x + 18, y + 17, 1.8f, c);
        gfx_line(x + 22, y + 8, x + 22, y + 20, 1.8f, c);
        gfx_line(x + 26, y + 5, x + 26, y + 23, 1.8f, c);
    }
}

const char *test_name(int i)
{
    switch (i) {
    case TEST_BATTERY: return T("Battery", "Pil");
    case TEST_STRESS: return T("CPU and memory", "İşlemci ve bellek");
    case TEST_CARD: return T("Memory card", "Hafıza kartı");
    case TEST_UMD: return T("UMD drive", "UMD sürücüsü");
    case TEST_WIFI: return "Wi-Fi";
    case TEST_MIC: return T("Microphone", "Mikrofon");
    case TEST_CONTROLS: return T("Buttons and stick", "Tuşlar ve analog");
    case TEST_SCREEN: return T("Screen", "Ekran");
    default: return T("Sound", "Ses");
    }
}

static const char *test_about(int i)
{
    switch (i) {
    case TEST_BATTERY: return T("wear, charging", "yıpranma, şarj");
    case TEST_STRESS: return T("about 2 min", "yaklaşık 2 dk");
    case TEST_CARD: return T("speed, capacity", "hız, kapasite");
    case TEST_UMD: return T("disc reading", "disk okuma");
    case TEST_WIFI: return T("networks, signal", "ağlar, sinyal");
    case TEST_MIC: return T("record, listen", "kaydet, dinle");
    case TEST_CONTROLS: return T("presses, drift", "basma, kayma");
    case TEST_SCREEN: return T("pixels, stains", "piksel, leke");
    default: return T("speakers, jack", "hoparlör, giriş");
    }
}

/* ---- the pulse of the first page ---- */
enum { BEAT = 160, PULSE_UP = 54, PULSE_H = 80, PULSE_MS = 4200, PULSE_GAP = 22 };

static float beat(int x) /* height of the line, up is positive */
{
    static const struct { float at, width, height; } part[] = {{38, 4.8f, 6.7f}, {68, 1.8f, -7.7f}, {73.6f, 2.2f, 48}, {80, 2.1f, -17.3f}, {112, 7.2f, 10.6f}};
    float y = 0;
    for (int i = 0; i < 5; i++) {
        float d = (x % BEAT - part[i].at) / part[i].width;
        if (d > -4 && d < 4)
            y += part[i].height * expf(-d * d / 2);
    }
    return y;
}

/* The shape is worked out once; every picture only colours it. It runs from left to right with a gap ahead of its bright head. */
static void pulse(int y)
{
    static unsigned char line[PULSE_H][SCREEN_W], glow[PULSE_H][SCREEN_W];
    static int ready;
    for (int i = 0; !ready && i < SCREEN_W; i += 2) {
        float x0 = i, y0 = PULSE_UP - beat(i), dx = 2, dy = PULSE_UP - beat(i + 2) - y0;
        for (int v = (int)(fminf(y0, y0 + dy) - 6); v <= fmaxf(y0, y0 + dy) + 6; v++)
            for (int u = i - 5; u <= i + 7; u++) {
                if (u < 0 || u >= SCREEN_W || v < 0 || v >= PULSE_H)
                    continue;
                float px = u + 0.5f - x0, py = v + 0.5f - y0, t = (px * dx + py * dy) / (dx * dx + dy * dy);
                t = t < 0 ? 0 : t > 1 ? 1 : t;
                px -= t * dx, py -= t * dy;
                float d = sqrtf(px * px + py * py), a = 1.7f - d, g = (5 - d) / 5;
                a = a < 0 ? 0 : a > 1 ? 1 : a;
                g = g < 0 ? 0 : g * g * 0.55f;
                if (a * 255 > line[v][u])
                    line[v][u] = a * 255;
                if (g * 255 > glow[v][u])
                    glow[v][u] = g * 255;
            }
    }
    ready = 1;
    int head = (int)((unsigned long long)(now_ms() % PULSE_MS) * SCREEN_W / PULSE_MS);
    for (int x = 0; x < SCREEN_W; x++) {
        if (x > head && x < head + PULSE_GAP)
            continue;
        int behind = x <= head ? head - x : head + SCREEN_W - x, bright = 256 - 192 * behind / SCREEN_W;
        unsigned c = RGB(88 - 6 * x / SCREEN_W, 166 + 42 * x / SCREEN_W, 255 - 125 * x / SCREEN_W); /* C_ACCENT to C_GREEN */
        for (int v = 0; v < PULSE_H; v++) {
            unsigned a = line[v][x] > glow[v][x] ? line[v][x] : glow[v][x];
            if (a)
                gfx_mix(x, y - PULSE_UP + v, c, a * bright >> 8);
        }
    }
    gfx_disc(head, y - beat(head), 3.5f, RGB(225, 255, 240));
}

/* ---- first page: language; the last choice is offered first ---- */
static void choose_language(void)
{
    char path[240];
    snprintf(path, sizeof path, "%slanguage.txt", folder);
    char c = 'e';
    SceUID f = sceIoOpen(path, PSP_O_RDONLY, 0);
    if (f >= 0) {
        sceIoRead(f, &c, 1);
        sceIoClose(f);
    }
    turkish = c == 't';
    int before = f >= 0 ? turkish : -1;
    while (!quit) {
        unsigned p = pressed();
        if (p & (PSP_CTRL_LEFT | PSP_CTRL_RIGHT))
            turkish = (p & PSP_CTRL_RIGHT) != 0;
        if (p & PSP_CTRL_CROSS)
            break;
        gfx_background();
        for (int i = 10; i < SCREEN_W; i += 20)
            gfx_rect(i, 0, 1, SCREEN_H, RGB(23, 30, 51));
        for (int i = 10; i < SCREEN_H; i += 20)
            gfx_rect(0, i, SCREEN_W, 1, RGB(23, 30, 51));
        gfx_center(F_BIG, 240, 28, C_TEXT, "PSP Health Check");
        gfx_center(F_BODY, 240, 56, C_DIM, "%s", T("How is your PSP doing?", "PSP'n ne durumda?"));
        pulse(138);
        for (int i = 0; i < 2; i++) {
            int x = 84 + i * 160, on = turkish == i;
            gfx_panel(x, 178, 152, 40, 20, on ? C_PANEL2 : C_PANEL, on ? C_ACCENT : C_LINE);
            gfx_center(F_BOLD, x + 76, 190, on ? C_TEXT : C_DIM, "%s", i ? "Türkçe" : "English");
        }
        hint(12, B_CROSS, T("Continue", "Devam"));
        gfx_right(F_BODY, 468, 247, C_DIM, "v" VERSION);
        show();
    }
    if (!quit && turkish != before) {
        f = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
        if (f >= 0) {
            sceIoWrite(f, turkish ? "t" : "e", 1);
            sceIoClose(f);
        }
    }
}

static int exit_callback(int a, int b, void *c) { quit = 1; return 0; }
static int callback_thread(SceSize n, void *p)
{
    sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", exit_callback, NULL));
    sceKernelSleepThreadCB();
    return 0;
}

int main(int argc, char **argv)
{
    static void (*const run[TESTS])(void) = {page_battery, page_stress, page_card, page_umd, page_wifi, page_mic, page_controls, page_screen, page_sound};
    int sel = 0;
    char path[240];
    char *slash = argc > 0 && argv[0] ? strrchr(argv[0], '/') : NULL;
    if (slash && slash - argv[0] < (int)sizeof folder - 2)
        snprintf(folder, sizeof folder, "%.*s", (int)(slash - argv[0]) + 1, argv[0]);
    SceUID t = sceKernelCreateThread("callbacks", callback_thread, 0x11, 0x1000, PSP_THREAD_ATTR_USER, NULL);
    if (t >= 0)
        sceKernelStartThread(t, 0, NULL);
    note("---- PSP Health Check " VERSION ", firmware %08x, free memory %u KB", sceKernelDevkitVersion(), sceKernelTotalFreeMemSize() >> 10);
    sceDisplaySetMode(0, SCREEN_W, SCREEN_H);
    gfx_background();
    show(); /* a picture before anything else is asked of the system */
    int clock = scePowerSetClockFrequency(333, 333, 166);
    note("screen on, clock %08x", clock);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    snprintf(path, sizeof path, "%shealth-test.tmp", folder);
    sceIoRemove(path); /* left over if the card test was cut off */
    fill_clean();
    for (int i = 0; i < TESTS; i++)
        advise(i, "", "");
    choose_language();
    find_model();
    battery_note("start");
    while (!quit) {
        unsigned p = pressed();
        if (p & PSP_CTRL_LEFT) sel = (sel + TESTS - 1) % TESTS;
        if (p & PSP_CTRL_RIGHT) sel = (sel + 1) % TESTS;
        if (p & PSP_CTRL_UP) sel = (sel + TESTS - 3) % TESTS;
        if (p & PSP_CTRL_DOWN) sel = (sel + 3) % TESTS;
        if (p & PSP_CTRL_CROSS)
            run[sel]();
        if (p & PSP_CTRL_TRIANGLE)
            page_report();
        int known = has_info(sel) && result[sel].state != ABSENT;
        if (known && (p & PSP_CTRL_SQUARE))
            page_info(sel);
        header("PSP Health Check");
        for (int i = 0; i < TESTS; i++) {
            int x = 12 + i % 3 * 155, y = 38 + i / 3 * 68, on = i == sel;
            State s = result[i].state;
            gfx_panel(x, y, 146, 62, 10, C_PANEL, on ? C_ACCENT : C_LINE);
            if (on)
                gfx_panel(x + 1, y + 1, 144, 60, 9, C_PANEL, C_ACCENT);
            icon(i, x + 10, y + 7, on ? C_ACCENT : C_DIM);
            if (s) {
                gfx_disc(x + 133, y + 15, 4, state_color(s));
                gfx_right(F_SMALL, x + 124, y + 8, state_color(s), "%s", state_name(s));
            } else
                gfx_right(F_SMALL, x + 136, y + 8, C_DIM, "%s", test_about(i));
            gfx_text(F_BOLD, x + 11, y + 40, s == ABSENT ? C_DIM : C_TEXT, "%s", test_name(i));
        }
        int end = hint(hint(12, B_CROSS, T("Start", "Başlat")), B_TRIANGLE, T("Status report", "Durum raporu"));
        if (known)
            hint(end, B_SQUARE, T("Good to know", "Bilgi"));
        gfx_right(F_BODY, 468, 247, C_DIM, T("%s   HOME: quit", "%s   HOME: çıkış"), model->name);
        show();
    }
    battery_note("end");
    sceKernelExitGame();
    return 0;
}
