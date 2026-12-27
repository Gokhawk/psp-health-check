/* Counts the access points in range and takes the strength of the best one. It joins no network, and no name or address is read. */
#include <pspkernel.h>
#include <psppower.h>
#include <psputility_netmodules.h>
#include <pspwlan.h>
#include "app.h"

int sceNetInit(int pool, int callout_prio, int callout_stack, int intr_prio, int intr_stack);
int sceNetTerm(void);
int sceNetInetInit(void);
int sceNetInetTerm(void);
int sceNetApctlInit(int stack, int prio);
int sceNetApctlTerm(void);
int sceNetApctlGetState(int *state);
int sceNetApctlScanUser(void);
int sceNetApctlGetBSSDescIDListUser(int *size, void *buf);
int sceNetApctlGetBSSDescEntryUser(int id, int code, void *info);

enum { STEPS = 5, STRENGTH = 4 };

static int bring_up(int *done) /* 0 or an error; *done: how many steps have to be undone */
{
    int e;
    *done = 0;
    if ((e = sceUtilityLoadNetModule(PSP_NET_MODULE_COMMON)) < 0) return e;
    *done = 1;
    if ((e = sceUtilityLoadNetModule(PSP_NET_MODULE_INET)) < 0) return e;
    *done = 2;
    if ((e = sceNetInit(0x20000, 0x20, 0x1000, 0x20, 0x1000)) < 0) return e;
    *done = 3;
    if ((e = sceNetInetInit()) < 0) return e;
    *done = 4;
    if ((e = sceNetApctlInit(0x1800, 0x30)) < 0) return e;
    *done = 5;
    return 0;
}

static void bring_down(int done)
{
    if (done >= 5) sceNetApctlTerm();
    if (done >= 4) sceNetInetTerm();
    if (done >= 3) sceNetTerm();
    if (done >= 2) sceUtilityUnloadNetModule(PSP_NET_MODULE_INET);
    if (done >= 1) sceUtilityUnloadNetModule(PSP_NET_MODULE_COMMON);
}

static int switch_on(void)
{
#ifdef FAKE_WIFI
    return 1;
#endif
    return sceWlanGetSwitchState() > 0;
}

static void waiting(int round)
{
    header("Wi-Fi");
    gfx_center(F_BOLD, 240, 100, C_TEXT, "%s", T("Looking for networks...", "Ağlar aranıyor..."));
    gfx_center(F_BODY, 240, 126, C_DIM, T("Scan %d of 3", "%d. tarama (en çok 3)"), round);
    show();
}

static int scan(int round, int *best) /* number of access points or an error */
{
    static unsigned list[256][2] __attribute__((aligned(64)));
    int e = sceNetApctlScanUser(), state = 0, size = sizeof list;
    if (e < 0)
        return e;
    unsigned start = now_ms();
    do { /* it takes a few seconds; the first state may still be the old one */
        waiting(round);
        e = sceNetApctlGetState(&state);
    } while (!quit && e >= 0 && now_ms() - start < 15000 && (state || now_ms() - start < 500));
    if (e < 0)
        return e;
    if (state)
        return -1;
    if ((e = sceNetApctlGetBSSDescIDListUser(&size, list)) < 0)
        return e;
    int n = size / 8;
    *best = 0;
    for (int i = 0; i < n && i < 256; i++) {
        unsigned char s[64] = {0};
        if (sceNetApctlGetBSSDescEntryUser(list[i][1], STRENGTH, s) >= 0 && s[0] > *best)
            *best = s[0];
    }
    return n;
}

void page_wifi(void)
{
    int found = 0, best = 0, off = 0, on = 0, done, e = 0, start = 0;
    while (!quit && !start) {
        unsigned p = pressed();
        int now = model->wifi && switch_on();
        if (now) on = 1; else off = 1;
        if (p & PSP_CTRL_CIRCLE)
            return;
        start = p & PSP_CTRL_CROSS && now;
        if (p & PSP_CTRL_SQUARE)
            page_info(TEST_WIFI);
        header("Wi-Fi");
        gfx_panel(12, 46, 456, 150, 8, C_PANEL, C_LINE);
        gfx_text(F_BOLD, 28, 60, C_TEXT, "%s", T("Radio test", "Kablosuz bağlantı testi"));
        gfx_text(F_BODY, 28, 86, C_TEXT, "%s", T("Counts the networks around you and measures the strongest signal.", "Çevredeki ağları sayar ve en güçlü sinyali ölçer."));
        gfx_text(F_BODY, 28, 106, C_TEXT, "%s", T("It joins no network and stores no network name.", "Hiçbir ağa bağlanmaz, ağ adı kaydetmez."));
        gfx_text(F_BODY, 28, 126, C_DIM, "%s", T("The PSP only sees 2.4 GHz networks. Stay near the router.", "PSP yalnızca 2,4 GHz ağları görür. Modeme yakın dur."));
        gfx_text(F_BOLD, 28, 160, now ? C_GREEN : model->wifi ? C_AMBER : C_DIM, "%s", !model->wifi ? T("This model has no Wi-Fi.", "Bu modelde Wi-Fi yok.") : now ? T("WLAN switch: on", "WLAN anahtarı: açık") : T("WLAN switch: off. Turn it on.", "WLAN anahtarı: kapalı. Anahtarı aç."));
        if (now)
            hint(hint(hint(12, B_CROSS, T("Start", "Başlat")), B_CIRCLE, T("Back", "Geri")), B_SQUARE, T("Good to know", "Bilgi"));
        else
            hint(hint(12, B_CIRCLE, T("Back", "Geri")), B_SQUARE, T("Good to know", "Bilgi"));
        show();
    }
    if (quit)
        return;
    waiting(1);
    scePowerSetClockFrequency(222, 222, 111); /* older firmware does not run the radio above this */
    e = bring_up(&done);
    int up = done;
    for (int i = 1; i <= 3 && !quit && !e; i++) {
        found = scan(i, &best);
        note("wifi: scan %d: %d (%08x), strongest %d %%", i, found, found, best);
        if (found)
            break;
    }
#ifdef FAKE_WIFI
    if (!e && found <= 0)
        found = 7, best = 83;
#endif
#ifdef FAULT
    found = -1;
#endif
    bring_down(done);
    scePowerSetClockFrequency(333, 333, 166);
    note("wifi: %d of %d steps, error %08x, switch seen off %d on %d", up, STEPS, e, off, on);
    if (quit)
        return;
    if (e)
        finish(TEST_WIFI, UNFINISHED, T("could not start (%08x)", "başlatılamadı (%08x)"), e);
    else if (found < 0 && !switch_on())
        finish(TEST_WIFI, UNFINISHED, "%s", T("the switch was turned off", "anahtar kapatıldı"));
    else if (found < 0)
        finish(TEST_WIFI, FAULTY, T("the scan failed (%08x)", "tarama başarısız (%08x)"), found);
    else if (!found)
        finish(TEST_WIFI, UNFINISHED, "%s", T("radio runs, no network found", "çalışıyor ama ağ bulunamadı"));
    else
        finish(TEST_WIFI, GOOD, T("%d networks, strongest %d%%", "%d ağ, en güçlüsü %%%d"), found, best);
    if (!e && found < 0)
        advise(TEST_WIFI, T("Switch the PSP off completely and run the test again.", "PSP'yi tamamen kapatıp aç ve testi tekrarla."), T("If it fails again, the Wi-Fi board is probably faulty.", "Yine olmazsa Wi-Fi kartı büyük olasılıkla arızalı."));
    else if (!e && !found)
        advise(TEST_WIFI, T("Go near a router with 2.4 GHz switched on and repeat.", "2,4 GHz yayını açık bir modeme yaklaşıp tekrarla."), T("If other devices see it, the antenna may be loose.", "Başka cihazlar görüyorsa anten gevşemiş olabilir."));
    while (!quit && !(pressed() & (PSP_CTRL_CIRCLE | PSP_CTRL_CROSS))) {
        const Result *r = &result[TEST_WIFI];
        header("Wi-Fi");
        gfx_panel(60, 70, 360, 110, 10, C_PANEL, state_color(r->state));
        gfx_center(F_BIG, 240, 86, state_color(r->state), "%s", state_name(r->state));
        gfx_center(F_BODY, 240, 118, C_TEXT, "%s", r->detail);
        if (found > 0)
            gfx_bar(120, 148, 240, 8, best, 100, best >= 30 ? C_GREEN : C_AMBER);
        hint(12, B_CIRCLE, T("Back", "Geri"));
        show();
    }
}
