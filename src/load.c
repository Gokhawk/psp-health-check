/* game load for the battery page: a 3D scene at up to 30 pictures a second, a busy CPU at 333 MHz and quiet sound.
 * It shows how long the battery lasts in a game, and checks the graphics chip: the same picture must come out the same every time. */
#include <pspkernel.h>
#include <pspaudio.h>
#include <pspgu.h>
#include <pspgum.h>
#include <psppower.h>
#include <math.h>
#include <string.h>
#include "app.h"

enum { TOP = 31, BOTTOM = 176, RINGS = 24, SIDES = 12, OBJECTS = 40, LEAST = 10, LAYERS = 6, GE_US = 27000, TEX = 64, HOT = 55, LOW = 8 };
typedef struct { float u, v, nx, ny, nz, x, y, z; } Vertex;
typedef struct { short u, v, x, y, z; } Corner;

static Vertex torus[RINGS][(SIDES + 1) * 2] __attribute__((aligned(64)));
static unsigned short texture[TEX * TEX] __attribute__((aligned(64)));
static Corner layer[2] __attribute__((aligned(64)));
static unsigned list[8192] __attribute__((aligned(64)));

static volatile int playing, sound_on;
static volatile unsigned ge_start, ge_us; /* the graphics chip's time for the last picture */
static void ge_done(int id) { ge_us = sceKernelGetSystemTimeLow() - ge_start; }

static void make_scene(void)
{
    for (int r = 0; r < RINGS; r++)
        for (int s = 0; s <= SIDES; s++)
            for (int k = 0; k < 2; k++) {
                float a = (r + 1 - k) * 2 * GU_PI / RINGS, b = s * 2 * GU_PI / SIDES;
                float nx = cosf(a) * cosf(b), ny = sinf(a) * cosf(b), nz = sinf(b);
                torus[r][s * 2 + k] = (Vertex){(r + 1 - k) * 4.0f / RINGS, s * 2.0f / SIDES, nx, ny, nz, cosf(a) + nx * 0.42f, sinf(a) + ny * 0.42f, nz * 0.42f};
            }
    for (int y = 0; y < TEX; y++)
        for (int x = 0; x < TEX; x++) {
            int v = 150 + ((x >> 3 ^ y >> 3) & 1) * 70 + ((x * 7 ^ y * 13) & 31);
            texture[y * TEX + x] = v >> 3 | (v >> 2) << 5 | (v >> 3) << 11;
        }
    layer[0] = (Corner){0, 0, 0, TOP, 0};
    layer[1] = (Corner){TEX, TEX, SCREEN_W, BOTTOM, 0};
    sceKernelDcacheWritebackAll();
}

static void setup(void)
{
    sceGuInit();
    sceGuSetCallback(GU_CALLBACK_FINISH, ge_done);
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, STRIDE);
    sceGuDispBuffer(SCREEN_W, SCREEN_H, (void *)0, STRIDE); /* only its size is used: gfx.c shows the pictures */
    sceGuDepthBuffer((void *)(3 * STRIDE * SCREEN_H * 4 - STRIDE * SCREEN_H * 4), STRIDE); /* behind the two pictures */
    sceGuOffset(2048 - SCREEN_W / 2, 2048 - SCREEN_H / 2);
    sceGuViewport(2048, 2048 - SCREEN_H / 2 + (TOP + BOTTOM) / 2, SCREEN_W, BOTTOM - TOP);
    sceGuDepthRange(65535, 0);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_CLIP_PLANES);
    sceGuFrontFace(GU_CCW);
    sceGuShadeModel(GU_SMOOTH);
    sceGuTexMode(GU_PSM_5650, 0, 0, 0);
    sceGuTexImage(0, TEX, TEX, TEX, texture);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexWrap(GU_REPEAT, GU_REPEAT);
    sceGuEnable(GU_TEXTURE_2D);
    ScePspFVector3 from = {0.4f, 0.7f, 1.0f};
    sceGuLight(0, GU_DIRECTIONAL, GU_DIFFUSE, &from);
    sceGuLightColor(0, GU_DIFFUSE, 0xffffffff);
    sceGuAmbient(0xff404040);
    sceGuEnable(GU_LIGHT0);
    sceGuFinish();
    sceGuSync(0, 0);
}

/* starts the graphics chip on one picture; objects: how many (fewer only to plant an error) */
static void draw_scene(float t, int objects)
{
    ge_start = sceKernelGetSystemTimeLow();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBufferList(GU_PSM_8888, (void *)(gfx_back() * STRIDE * SCREEN_H * 4), STRIDE);
    sceGuScissor(0, TOP, SCREEN_W, BOTTOM);
    sceGuClearColor(RGB(16, 20, 38));
    sceGuClearDepth(0);
    sceGuDisable(GU_BLEND);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumPerspective(50, (float)SCREEN_W / (BOTTOM - TOP), 1, 60);
    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    sceGumMatrixMode(GU_MODEL);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuEnable(GU_LIGHTING);
    for (int i = 0; i < objects; i++) {
        static const unsigned color[] = {C_ACCENT, C_GREEN, C_AMBER, C_RED, RGB(190, 140, 255)};
        ScePspFVector3 at = {(i % 10 - 4.5f) * 2.7f, (i / 10 - 1.5f) * 2.4f, -13 - 3 * sinf(t + i * 0.7f)};
        ScePspFVector3 turn = {t + i, t * 0.7f + i * 0.5f, 0};
        sceGumLoadIdentity();
        sceGumTranslate(&at);
        sceGumRotateXYZ(&turn);
        sceGuMaterial(GU_AMBIENT_AND_DIFFUSE, color[i % 5]);
        for (int r = 0; r < RINGS; r++)
            sceGumDrawArray(GU_TRIANGLE_STRIP, GU_TEXTURE_32BITF | GU_NORMAL_32BITF | GU_VERTEX_32BITF | GU_TRANSFORM_3D, (SIDES + 1) * 2, 0, torus[r]);
    }
    sceGuDisable(GU_LIGHTING);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuColor(0x06ffffff);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    for (int i = 0; i < LAYERS; i++) /* haze: many pixels over each other, as effects in games */
        sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, layer);
    sceGuFinish();
}

static unsigned picture_sum(void)
{
    const unsigned *p = gfx_vram(gfx_back());
    unsigned s = 0;
    for (int y = TOP; y < BOTTOM; y++)
        for (int x = 0; x < SCREEN_W; x++)
            s = (s << 5 | s >> 27) ^ (p[y * STRIDE + x] & 0xffffff);
    return s;
}

/* keeps the CPU at work until the time is over, about as much as a demanding game */
static float work(unsigned until)
{
    static float a = 1.2345f;
    while ((int)(until - sceKernelGetSystemTimeLow()) > 0)
        for (int i = 0; i < 500; i++)
            a = sqrtf(a * 0.777f + 1.5f) + (float)(i & 255) / (a + 1);
    return a;
}

static int sound_thread(SceSize n, void *p)
{
    enum { N = 1024 };
    static short s[2][N * 2] __attribute__((aligned(64)));
    static const float chord[4][3] = {{440, 554.4f, 659.3f}, {392, 493.9f, 587.3f}, {349.2f, 440, 523.3f}, {392, 493.9f, 659.3f}}; /* the small speakers hardly play lower notes */
    float phase[3] = {0, 0, 0}, loud = 0;
    int ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, N, PSP_AUDIO_FORMAT_STEREO);
    for (unsigned b = 0; playing && ch >= 0; b++) {
        short *d = s[b & 1];
        for (int i = 0; i < N; i++) {
            float v = 0, want = sound_on ? 1 : 0;
            loud += (want - loud) * 0.0005f; /* no click when it is switched */
            for (int k = 0; k < 3; k++) {
                phase[k] += 2 * GU_PI * chord[b / 86 & 3][k] / 44100;
                if (phase[k] > 2 * GU_PI)
                    phase[k] -= 2 * GU_PI;
                v += sinf(phase[k]);
            }
            d[i * 2] = d[i * 2 + 1] = (short)(v * 5000 * loud);
        }
        sceKernelDcacheWritebackRange(d, sizeof s[0]);
        sceAudioOutputBlocking(ch, PSP_AUDIO_VOLUME_MAX, d);
    }
    if (ch >= 0) {
        while (sceAudioGetChannelRestLength(ch) > 0)
            sceKernelDelayThread(1000);
        sceAudioChRelease(ch);
    }
    return 0;
}

void page_load(void)
{
    enum { CHECK = 10000, EMPTY_MV = 3500 };
    unsigned start = now_ms(), last = start, checked = start, second = start, first_sum = 0;
    int fps = 0, count = 0, pictures = 0, bad = 0, minutes = 0, whole = 0, lost = 0, stop = 0, objects = OBJECTS, steps = 0;
    unsigned cpu_us = 0, ge_most = 0;
    make_scene();
    setup();
    playing = sound_on = 1;
    SceUID th = sceKernelCreateThread("load sound", sound_thread, 0x12, 0x2000, PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU, NULL);
    if (th >= 0)
        sceKernelStartThread(th, 0, NULL);
    battery_note("game load start");
    drain_reset();
    while (!quit && !stop) {
        unsigned t0 = sceKernelGetSystemTimeLow(), p = pressed(), t = now_ms();
        if (p & PSP_CTRL_CIRCLE)
            break;
        if (p & PSP_CTRL_SQUARE)
            sound_on = !sound_on;
        if (++steps <= 60 && steps % 10 == 0 && ge_us > GE_US && objects > LEAST) /* the first two seconds: as much as 30 pictures a second allow */
            objects -= 5;
        if (steps == 60)
            note("game load: %d objects, graphics %u us, processor %u us before its extra work", objects, ge_us, cpu_us);
        if (steps > 60 && ge_us > ge_most)
            ge_most = ge_us;
        if (steps > 60 && (!pictures || t - checked > CHECK)) { /* one picture that is not shown: must be the first one again */
            checked = t;
#ifdef FAULT
            draw_scene(1, objects - (pictures == 2));
#else
            draw_scene(1, objects);
#endif
            sceGuSync(0, 0);
            unsigned sum = picture_sum();
            if (!pictures++)
                first_sum = sum;
            else
                bad += sum != first_sum;
        }
        draw_scene((t - start) * 0.0006f, objects);
        Battery b = battery_read();
        header(T("Game load", "Oyun yükü"));
        gfx_rect(0, BOTTOM, SCREEN_W, SCREEN_H - BOTTOM, RGB(20, 26, 46));
        char volt[16];
        snprintf(volt, sizeof volt, "%d%s%02d V", b.mv / 1000, T(".", ","), b.mv % 1000 / 10);
        gfx_text(F_BODY, 16, 182, C_TEXT, T("%d pictures/s    CPU %d MHz    %d °C    %s", "%d kare/sn    İşlemci %d MHz    %d °C    %s"), fps, scePowerGetCpuClockFrequencyInt(), b.celsius > 0 ? b.celsius : 0, volt);
        unsigned gone = (t - start) / 1000;
        gfx_right(F_BODY, 464, 182, C_DIM, "%u:%02u:%02u", gone / 3600, gone / 60 % 60, gone % 60);
        if ((lost = drain(&minutes, &whole)))
            gfx_text(F_BOLD, 16, 202, C_GREEN, T("A full charge in games: about %d h %02d min", "Oyunda dolu pil: yaklaşık %d sa %02d dk"), whole / 60, whole % 60);
        else
            gfx_text(F_BODY, 16, 202, b.plugged ? C_AMBER : C_DIM, "%s", b.plugged ? T("Pull the charger out to time the battery.", "Süreyi ölçmek için şarj aletini çıkar.") : T("The first estimate comes after 10 minutes. 30 are better.", "İlk tahmin 10 dakika sonra gelir. 30 dakika daha doğru sonuç verir."));
        gfx_text(F_BODY, 16, 222, bad ? C_RED : C_DIM, bad ? T("Graphics chip: %d of %d pictures differ", "Grafik işlemcisi: %d / %d kare farklı") : T("Graphics chip: %d errors in %d checked pictures", "Grafik işlemcisi: %d hata, %d kare denetlendi"), bad, pictures);
        hint(hint(12, B_CIRCLE, T("Stop", "Bitir")), B_SQUARE, sound_on ? T("Sound off", "Sesi kapat") : T("Sound on", "Sesi aç"));
        cpu_us = sceKernelGetSystemTimeLow() - t0;
        work(t0 + 20000);
        sceGuSync(0, 0);
        show_around(TOP, BOTTOM);
        count++;
        if (t - second >= 1000)
            fps = (count * 1000 + (t - second) / 2) / (t - second), count = 0, second = t;
        battery_csv("game", fps);
        if (t - last > 60000) {
            last = t;
            battery_note("game load");
            note("game load: %d pictures a second, graphics %u us (most %u), processor %u us + extra work, %d of %d checked pictures wrong", fps, ge_us, ge_most, cpu_us, bad, pictures);
        }
        stop = b.celsius >= HOT ? 1 : b.present && !b.plugged && b.percent >= 0 && b.percent < LOW ? 2 : battery_empty(EMPTY_MV) ? 2 : 0;
    }
    playing = 0;
    sceGuSync(0, 0);
    sceGuTerm();
    if (th >= 0) {
        sceKernelWaitThreadEnd(th, NULL);
        sceKernelDeleteThread(th);
    }
    battery_note("game load end");
    note("game load: %u s, %d pictures a second, %d of %d checked pictures wrong%s", (now_ms() - start) / 1000, fps, bad, pictures, stop == 1 ? "; STOPPED: hot" : stop == 2 ? "; STOPPED: battery low" : "");
    if (lost)
        note("game load drain: %d %% in %d min, a full charge about %d min", lost, minutes, whole), load_minutes = whole;
    if (pictures > 1)
        fault_stays(TEST_STRESS, 2, bad ? FAULTY : GOOD);
    if (bad) {
        finish(TEST_STRESS, FAULTY, T("graphics chip: %d of %d pictures differ", "grafik işlemcisi: %d / %d kare farklı"), bad, pictures);
        advise(TEST_STRESS, T("Switch the PSP off, let it cool down and run the test again.", "PSP'yi kapat, soğumasını bekle ve testi tekrarla."), T("If errors come back, the hardware is probably faulty.", "Hata tekrarlarsa donanım büyük olasılıkla arızalıdır."));
    }
    load_stopped = stop;
    drain_reset(); /* the light load is timed on its own */
}
