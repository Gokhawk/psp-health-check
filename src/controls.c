/* buttons and stick, screen, sound: what the user has to judge */
#include <pspkernel.h>
#include <pspaudio.h>
#include <psphprm.h>
#include <math.h>
#include <stdlib.h>
#include "app.h"

/* ---- buttons and analog stick ---- */
enum { ALL_KEYS = PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER | PSP_CTRL_UP | PSP_CTRL_DOWN | PSP_CTRL_LEFT | PSP_CTRL_RIGHT | PSP_CTRL_CROSS |
                  PSP_CTRL_CIRCLE | PSP_CTRL_TRIANGLE | PSP_CTRL_SQUARE | PSP_CTRL_START | PSP_CTRL_SELECT };
static unsigned seen;

static unsigned key_color(unsigned bit) { return pad.Buttons & bit ? C_AMBER : seen & bit ? C_GREEN : C_PANEL2; }

static void key(int x, int y, int w, int h, int r, unsigned bit, const char *name)
{
    unsigned lit = (pad.Buttons | seen) & bit;
    gfx_round(x, y, w, h, r, key_color(bit));
    if (*name)
        gfx_center(F_SMALL, x + w / 2, y + h / 2 - 7, lit ? RGB(12, 20, 34) : C_TEXT, "%s", name);
}

static void face(int cx, int cy, unsigned bit, Button b)
{
    gfx_disc(cx, cy, 12, key_color(bit));
    gfx_button(b, cx - 8, cy - 8);
}

void page_controls(void)
{
    enum { REST = 60 };
    int rest = 0, held = 0, x0 = 255, x1 = 0, y0 = 255, y1 = 0, rx = 0, ry = 0, dx = 0, dy = 0, drift = 0;
    seen = 0;
    while (!quit && held < 60) {
        pressed();
        int x = pad.Lx, y = pad.Ly;
        seen |= pad.Buttons & ALL_KEYS;
        if (rest < REST) { /* the first second, stick untouched */
            rx += x, ry += y;
            if (++rest == REST) {
                dx = rx / REST - 128, dy = ry / REST - 128;
                drift = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
            }
        }
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
        held = (pad.Buttons & (PSP_CTRL_START | PSP_CTRL_SELECT)) == (PSP_CTRL_START | PSP_CTRL_SELECT) ? held + 1 : 0;
        header(T("Buttons and stick", "Tuşlar ve analog"));
        gfx_panel(12, 50, 456, 124, 24, C_PANEL, C_LINE);
        key(30, 38, 90, 18, 8, PSP_CTRL_LTRIGGER, "L");
        key(360, 38, 90, 18, 8, PSP_CTRL_RTRIGGER, "R");
        key(65, 72, 20, 26, 5, PSP_CTRL_UP, "");
        key(65, 122, 20, 26, 5, PSP_CTRL_DOWN, "");
        key(37, 100, 26, 20, 5, PSP_CTRL_LEFT, "");
        key(87, 100, 26, 20, 5, PSP_CTRL_RIGHT, "");
        face(405, 82, PSP_CTRL_TRIANGLE, B_TRIANGLE);
        face(405, 138, PSP_CTRL_CROSS, B_CROSS);
        face(377, 110, PSP_CTRL_SQUARE, B_SQUARE);
        face(433, 110, PSP_CTRL_CIRCLE, B_CIRCLE);
        key(272, 148, 54, 16, 8, PSP_CTRL_SELECT, "SELECT");
        key(272, 126, 54, 16, 8, PSP_CTRL_START, "START");
        gfx_panel(150, 60, 104, 104, 8, RGB(18, 24, 40), C_LINE); /* 0..255 on 96 pixels */
        gfx_rect(154 + 48, 64, 1, 96, C_LINE);
        gfx_rect(154, 64 + 48, 96, 1, C_LINE);
        gfx_panel(154 + x0 * 96 / 256, 64 + y0 * 96 / 256, (x1 - x0) * 96 / 256 + 2, (y1 - y0) * 96 / 256 + 2, 2, RGB(30, 44, 74), C_ACCENT);
        gfx_disc(154 + x * 96 / 256.0f, 64 + y * 96 / 256.0f, 4, C_AMBER);
        gfx_text(F_SMALL, 272, 64, C_DIM, "%s", T("Stick", "Analog"));
        gfx_text(F_BODY, 272, 78, C_TEXT, "X %d", x);
        gfx_text(F_BODY, 272, 94, C_TEXT, "Y %d", y);
        if (rest < REST)
            gfx_text(F_BODY, 16, 182, C_AMBER, "%s", T("Do not touch the stick: measuring its rest position...", "Analoga dokunma, boştaki yeri ölçülüyor..."));
        else
            gfx_text(F_BODY, 16, 182, drift <= 20 ? C_GREEN : drift < 50 ? C_AMBER : C_RED, T("Drift at rest: X %+d, Y %+d  (%s)", "Boşta kayma: X %+d, Y %+d  (%s)"), dx, dy,
                     drift <= 20 ? T("good", "iyi") : drift < 50 ? T("some drift", "biraz kaymış") : T("strong drift", "çok kaymış"));
        gfx_text(F_BODY, 16, 200, C_TEXT, T("Reached: X %d to %d, Y %d to %d  (ideal 0 to 255)", "Ulaşılan uçlar: X %d - %d, Y %d - %d  (ideal 0 - 255)"), x0, x1, y0, y1);
        if (seen == ALL_KEYS)
            gfx_text(F_BODY, 16, 218, C_GREEN, "%s", T("All buttons work. Turn the stick along its edge.", "Bütün tuşlar çalışıyor. Analogu kenarından çevir."));
        else
            gfx_text(F_BODY, 16, 218, C_DIM, "%s", T("Press every button and turn the stick along its edge.", "Her tuşa bas, analogu kenarından tam çevir."));
        hint(12, -1, T("Hold START + SELECT for one second to go back", "Geri dönmek için START + SELECT'i 1 saniye basılı tut"));
        show();
    }
    int reach = x0 <= 40 && y0 <= 40 && x1 >= 215 && y1 >= 215;
    note("controls: seen %08x, never pressed %08x; stick rest %+d %+d, reach x %d-%d y %d-%d", seen, ALL_KEYS & ~seen, dx, dy, x0, x1, y0, y1);
    if (rest < REST || seen != ALL_KEYS)
        finish(TEST_CONTROLS, UNFINISHED, T("%d of 12 buttons pressed", "12 tuştan %d tanesine basıldı"), __builtin_popcount(seen));
    else if (x1 - x0 < 60 && y1 - y0 < 60)
        finish(TEST_CONTROLS, UNFINISHED, "%s", T("buttons work, stick was not turned", "tuşlar çalışıyor, analog çevrilmedi"));
    else if (drift >= 50)
        finish(TEST_CONTROLS, FAULTY, T("stick drifts by %d", "analog %d birim kaymış"), drift);
    else if (drift > 20 || !reach)
        finish(TEST_CONTROLS, WORN, "%s", drift > 20 ? T("stick drifts a little", "analog biraz kaymış") : T("stick does not reach every edge", "analog her kenara ulaşmıyor"));
    else
        finish(TEST_CONTROLS, GOOD, T("all buttons work, stick off by %d", "bütün tuşlar çalışıyor, analog kayması %d"), drift);
    if (rest == REST && drift > 20)
        advise(TEST_CONTROLS, T("The stick rests off its centre: characters may walk by themselves.", "Analog ortada durmuyor: karakter kendi kendine yürüyebilir."), T("Clean around it; if it stays, the stick can be replaced.", "Çevresini temizle; düzelmezse analog değiştirilebilir."));
    else if (rest == REST && !reach)
        advise(TEST_CONTROLS, T("The stick did not reach every edge.", "Analog her kenara ulaşmadı."), T("Repeat the test and turn it fully along the edge.", "Testi tekrarla, analogu kenarından tam çevir."));
}

/* ---- screen ---- */
void page_screen(void)
{
    static const unsigned plain[] = {RGB(0, 0, 0), RGB(255, 255, 255), RGB(255, 0, 0), RGB(0, 255, 0), RGB(0, 0, 255), RGB(128, 128, 128)};
    int k = -1;
    while (!quit && k < 7) {
        unsigned p = pressed();
        if (p & PSP_CTRL_CIRCLE)
            break;
        if (p & PSP_CTRL_CROSS && ++k > 6)
            break;
        if (k < 0) {
            if (p & PSP_CTRL_SQUARE)
                page_info(TEST_SCREEN);
            header(T("Screen", "Ekran"));
            gfx_panel(12, 46, 456, 130, 8, C_PANEL, C_LINE);
            gfx_text(F_BOLD, 28, 60, C_TEXT, "%s", T("Look for dots, lines and stains", "Nokta, çizgi ve leke ara"));
            gfx_text(F_BODY, 28, 86, C_TEXT, "%s", T("Six plain colours and one gradient fill the screen.", "Ekranı sırayla 6 düz renk ve bir renk geçişi kaplar."));
            gfx_text(F_BODY, 28, 106, C_TEXT, "%s", T("A dot in another colour is a dead or stuck pixel.", "Farklı renkte kalan nokta, ölü ya da takılı pikseldir."));
            gfx_text(F_BODY, 28, 136, C_DIM, "%s", T("Full brightness and a dark room help.", "Parlaklığı aç, mümkünse karanlıkta bak."));
            if (model->scan_lines)
                gfx_text(F_BODY, 28, 154, C_DIM, "%s", T("Faint horizontal lines all over are normal on this model.", "Bütün ekrandaki silik yatay çizgiler bu modelde normaldir."));
            hint(hint(hint(12, B_CROSS, T("Next colour", "Sonraki renk")), B_CIRCLE, T("Back", "Geri")), B_SQUARE, T("Good to know", "Bilgi"));
        } else if (k < 6)
            gfx_fill(plain[k]);
        else
            for (int y = 0; y < SCREEN_H; y++)
                for (int x = 0; x < SCREEN_W; x++) {
                    unsigned v = x * 255 / (SCREEN_W - 1);
                    gfx_pixel(x, y, 0xff000000 | (y < 68 ? v : y < 136 ? v << 8 : y < 204 ? v << 16 : v * 0x010101));
                }
        show();
    }
    if (quit || k < 0)
        return;
    note("screen: %d of 7 pictures shown", k > 6 ? 7 : k + 1);
    if (k < 7) {
        finish(TEST_SCREEN, UNFINISHED, "%s", T("not all pictures seen", "bütün resimlere bakılmadı"));
        return;
    }
    int clean = ask(T("Screen", "Ekran"), T("Did every picture look clean?", "Bütün resimler temiz miydi?"), T("No odd dots, lines or stains", "Farklı nokta, çizgi ya da leke yok"));
    if (clean >= 0)
        finish(TEST_SCREEN, clean ? GOOD : FAULTY, "%s", clean ? T("looks clean", "temiz görünüyor") : T("dots, lines or stains seen", "nokta, çizgi ya da leke görüldü"));
    if (clean == 0)
        advise(TEST_SCREEN, T("A few single dots are harmless.", "Tek tük noktalar zararsızdır."), T("Growing lines or stains mean the screen needs replacing.", "Büyüyen çizgi ya da lekede ekranın değişmesi gerekir."));
}

/* ---- sound ---- */
static int jack; /* 1: seen without a plug, 2: with one */

static int plugged_in(void)
{
#ifdef FAKE_JACK
    return now_ms() / 2000 & 1;
#endif
    return sceHprmIsHeadphoneExist() > 0;
}

static void page(int side, int playing)
{
    static const int box[] = {24, 176, 328};
    const char *name[] = {T("Left", "Sol"), T("Both", "İkisi"), T("Right", "Sağ")};
    const char *how[] = {T("D-pad left", "Yön tuşu sol"), T("Cross button", "Çarpı tuşu"), T("D-pad right", "Yön tuşu sağ")};
    header(T("Sound", "Ses"));
    for (int i = 0; i < 3; i++) {
        int on = playing && side == i;
        gfx_panel(box[i], 50, 128, 84, 8, on ? C_PANEL2 : C_PANEL, on ? C_ACCENT : C_LINE);
        gfx_center(F_BIG, box[i] + 64, 64, on ? C_ACCENT : C_TEXT, "%s", name[i]);
        gfx_center(F_SMALL, box[i] + 64, 104, C_DIM, "%s", how[i]);
    }
    gfx_text(F_BODY, 24, 146, C_TEXT, "%s", T("Each key plays an even tone of one second.", "Her tuş 1 saniyelik düz bir ses çalar."));
    gfx_text(F_BODY, 24, 164, C_TEXT, "%s", T("It must be clean: no crackle, no gaps.", "Ses temiz olmalı: cızırtı ve kesinti olmamalı."));
    gfx_text(F_BODY, 24, 182, C_DIM, "%s", T("Set the volume to the middle first. Try headphones too.", "Önce sesi ortaya getir. Kulaklıkla da dene."));
    if (model->speakers == 1)
        gfx_text(F_BODY, 24, 204, C_AMBER, "%s", T("This model has one speaker: left and right differ only in headphones.", "Bu modelde tek hoparlör var: sol ve sağ yalnızca kulaklıkta ayrılır."));
    int in = plugged_in();
    jack |= in ? 2 : 1;
    gfx_text(F_BODY, 24, 226, jack == 3 ? C_GREEN : C_DIM, "%s", jack == 3 ? T("Headphone socket: notices the plug", "Kulaklık girişi: fişi algılıyor") : in ? T("Headphones plugged in. Pull them out to test the speakers.", "Kulaklık takılı. Hoparlör için çıkar.") : T("Plug in headphones to test the socket.", "Girişi denemek için kulaklık tak."));
    hint(hint(12, B_CIRCLE, T("Back", "Geri")), B_SQUARE, T("Good to know", "Bilgi"));
}

void page_sound(void)
{
    enum { N = 1024, BLOCKS = 43 };
    static short s[2][N * 2] __attribute__((aligned(64))); /* two: the hardware may still read the last one */
    int ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, N, PSP_AUDIO_FORMAT_STEREO), heard = 0;
    jack = 0;
    note("sound: channel %d", ch);
    while (!quit && ch >= 0) {
        unsigned p = pressed();
        if (p & PSP_CTRL_CIRCLE)
            break;
        if (p & PSP_CTRL_SQUARE)
            page_info(TEST_SOUND);
        int side = p & PSP_CTRL_LEFT ? 0 : p & PSP_CTRL_CROSS ? 1 : p & PSP_CTRL_RIGHT ? 2 : -1;
        page(side, side >= 0);
        show();
        if (side < 0)
            continue;
        heard |= 1 << side;
        float phase = 0;
        for (int b = 0; b < BLOCKS && !quit; b++) { /* nothing is drawn in here: a late block would crackle by itself */
            short *d = s[b & 1];
            for (int i = 0; i < N; i++) {
                float e = b == 0 ? i / (float)N : b == BLOCKS - 1 ? (N - 1 - i) / (float)N : 1; /* soft start and end */
                short v = (short)(sinf(phase) * 9000 * e);
                phase += 2 * 3.14159265f * 440 / 44100;
                if (phase > 6.2831853f)
                    phase -= 6.2831853f;
                d[i * 2] = side != 2 ? v : 0;
                d[i * 2 + 1] = side != 0 ? v : 0;
            }
            sceKernelDcacheWritebackRange(d, sizeof s[0]);
            sceAudioOutputBlocking(ch, PSP_AUDIO_VOLUME_MAX, d);
        }
    }
    if (ch >= 0) {
        while (sceAudioGetChannelRestLength(ch) > 0)
            sceKernelDelayThread(1000);
        sceAudioChRelease(ch);
    }
    if (quit || (ch >= 0 && !heard))
        return;
    note("sound: played left %d both %d right %d, socket seen empty %d plugged %d", heard & 1, heard >> 1 & 1, heard >> 2, jack & 1, jack >> 1);
    if (ch < 0)
        finish(TEST_SOUND, FAULTY, T("no sound channel (%08x)", "ses kanalı açılamadı (%08x)"), ch);
    else if ((heard & 5) != 5)
        finish(TEST_SOUND, UNFINISHED, "%s", T("left and right not both played", "sol ve sağın ikisi de çalınmadı"));
    else {
        int clean = ask(T("Sound", "Ses"), T("Was the sound clean on both sides?", "Ses iki tarafta da temiz miydi?"), T("No crackle, no gaps", "Cızırtı ya da kesinti yok"));
        if (clean >= 0)
            finish(TEST_SOUND, clean ? GOOD : FAULTY, "%s", clean ? jack == 3 ? T("clean, headphone socket works", "temiz, kulaklık girişi çalışıyor") : T("clean, socket not tested", "temiz, kulaklık girişi denenmedi") : T("crackle, gaps or a silent side", "cızırtı, kesinti ya da sessiz taraf var"));
        if (clean == 0)
            advise(TEST_SOUND, T("Try headphones: if they are clean, a speaker is at fault.", "Kulaklıkla dene: orada temizse sorun hoparlördedir."), T("If not, the headphone socket or the sound circuit is.", "Orada da varsa kulaklık girişi ya da ses devresidir."));
    }
}
