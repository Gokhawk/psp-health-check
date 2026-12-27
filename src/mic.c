/* Records three seconds and plays them back. The recording is only in memory and is wiped when the page closes. */
#include <pspkernel.h>
#include <pspaudio.h>
#include <string.h>
#include "app.h"

enum { N = 1024, RATE = 44100, BLOCKS = 3 * RATE / N };
static short voice[BLOCKS][N] __attribute__((aligned(64)));

static int record(int *peak) /* 0 or an error */
{
    long long sum = 0;
    int lo = 32767, hi = -32768, e = 0;
    for (int b = -4; b < BLOCKS && !quit; b++) { /* the first blocks may hold a click from switching on */
        short *d = voice[b < 0 ? 0 : b];
        sceKernelDcacheWritebackInvalidateRange(d, sizeof voice[0]);
        if ((e = sceAudioInputBlocking(N, RATE, d)) < 0)
            return e;
#ifdef FAKE_MIC
        for (int i = 0; i < N; i++)
            d[i] = (short)((i * 73 % 200 - 100) * (b & 31) * FAKE_MIC);
#endif
    }
    for (int b = 0; b < BLOCKS; b++)
        for (int i = 0; i < N; i++) {
            int v = voice[b][i];
            sum += v;
            if (v < lo) lo = v;
            if (v > hi) hi = v;
        }
    int mean = (int)(sum / (BLOCKS * N));
    *peak = hi - mean > mean - lo ? hi - mean : mean - lo;
    return 0;
}

static void draw(const char *line, unsigned color, int tries, int peak)
{
    header(T("Microphone", "Mikrofon"));
    gfx_panel(12, 46, 456, 160, 8, C_PANEL, C_LINE);
    gfx_text(F_BOLD, 28, 58, C_TEXT, "%s", T("Record and listen", "Kaydet ve dinle"));
    gfx_text(F_BODY, 28, 82, C_TEXT, "%s", T("Records your voice for 3 seconds, then plays it back.", "Sesini 3 saniye kaydeder, sonra geri çalar."));
    gfx_text(F_BODY, 28, 100, C_TEXT, "%s", T("The recording is not saved to the card.", "Kayıt karta yazılmaz."));
    if (!model->mic)
        gfx_text(F_BODY, 28, 118, C_AMBER, "%s", T("No built-in microphone: needs a PSP headset with one.", "Dahili mikrofon yok: mikrofonlu PSP kulaklığı gerekir."));
    gfx_text(F_BOLD, 28, 142, color, "%s", line);
    if (tries) { /* the wave of the recording */
        for (int x = 0; x < 424; x++) {
            int lo = 0, hi = 0, from = x * (BLOCKS * N / 424);
            for (int i = 0; i < BLOCKS * N / 424; i += 8) {
                int v = voice[(from + i) / N][(from + i) % N];
                if (v < lo) lo = v;
                if (v > hi) hi = v;
            }
            int top = peak > 2000 ? peak : 2000, a = hi * 17 / top, b = lo * 17 / top;
            a = a > 17 ? 17 : a, b = b < -17 ? -17 : b;
            gfx_rect(28 + x, 184 - a, 1, a - b + 1, C_ACCENT);
        }
    }
}

void page_mic(void)
{
    int tries = 0, peak = 0, e = sceAudioInputInit(0, 4096, 0), ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, N, PSP_AUDIO_FORMAT_MONO);
    note("mic: init %08x, channel %d", e, ch);
    while (!quit && e >= 0 && ch >= 0) {
        unsigned p = pressed();
        if (p & PSP_CTRL_CIRCLE)
            break;
        if (p & PSP_CTRL_SQUARE)
            page_info(TEST_MIC);
        if (p & PSP_CTRL_CROSS) {
            draw(T("Speak now...", "Şimdi konuş..."), C_AMBER, 0, 0);
            show(); /* nothing is drawn while blocks come and go: that would leave gaps */
            e = record(&peak);
            note("mic: recorded %08x, peak %d", e, peak);
            if (e < 0)
                break;
            tries++;
            draw(T("Playing...", "Çalıyor..."), C_ACCENT, tries, peak);
            show();
            sceKernelDcacheWritebackRange(voice, sizeof voice);
            for (int b = 0; b < BLOCKS && !quit; b++)
                sceAudioOutputBlocking(ch, PSP_AUDIO_VOLUME_MAX, voice[b]);
            continue;
        }
        int quiet = tries && peak < 200, loud = peak > 32000;
        draw(!tries ? T("Press the cross button and speak.", "Çarpı tuşuna bas ve konuş.") : quiet ? T("Almost nothing was recorded. Try louder.", "Neredeyse ses yok. Daha yüksek sesle dene.") : loud ? T("Too loud, the recording is clipped. Try from further away.", "Çok yüksek, kayıt kırpıldı. Biraz uzaktan dene.") : T("Recorded. You can repeat it or go on.", "Kaydedildi. Tekrarlayabilir ya da bitirebilirsin."),
             quiet || loud ? C_AMBER : C_TEXT, tries, peak);
        hint(hint(hint(12, B_CROSS, T("Record", "Kaydet")), B_CIRCLE, tries ? T("Done", "Bitir") : T("Back", "Geri")), B_SQUARE, T("Good to know", "Bilgi"));
        show();
    }
    if (ch >= 0) {
        while (sceAudioGetChannelRestLength(ch) > 0)
            sceKernelDelayThread(1000);
        sceAudioChRelease(ch);
    }
    memset(voice, 0, sizeof voice);
    if (quit || (e >= 0 && ch >= 0 && !tries))
        return;
    if (e < 0 || ch < 0)
        finish(TEST_MIC, model->mic ? FAULTY : UNFINISHED, T("could not record (%08x)", "kayıt yapılamadı (%08x)"), e < 0 ? e : ch);
    else if (!peak)
        finish(TEST_MIC, model->mic ? FAULTY : UNFINISHED, "%s", T("no signal at all", "hiç sinyal yok"));
    else {
        int clear = ask(T("Microphone", "Mikrofon"), T("Could you hear yourself clearly?", "Sesini net duydun mu?"), T("Some noise is normal", "Biraz hışırtı normaldir"));
        if (clear >= 0)
            finish(TEST_MIC, clear ? GOOD : FAULTY, "%s", clear ? T("the voice is clear", "ses net") : T("weak, noisy or silent", "zayıf, gürültülü ya da sessiz"));
    }
    if (result[TEST_MIC].state == FAULTY)
        advise(TEST_MIC, T("Check that the small microphone hole is not blocked.", "Küçük mikrofon deliği tıkalı mı diye bak."), T("If the sound test is clean, the microphone is at fault.", "Ses testi temizse sorun mikrofondadır."));
}
