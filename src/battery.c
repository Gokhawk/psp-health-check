#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <psppower.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "app.h"

/* drain since the charger was pulled */
static unsigned drain_from;
static int drain_percent, drain_mah;

/* Percent lost, 0: too early to say; *whole: minutes a full charge would last at this load.
 * From the mAh if there are any: a PSP-3000 showed 100 % for 18 minutes while 65 mAh were already gone. */
int drain(int *minutes, int *whole)
{
    Battery b = battery_read();
#ifdef FAKE_BATTERY
    *minutes = (now_ms() - drain_from) / 1000;
#else
    *minutes = (now_ms() - drain_from) / 60000;
#endif
    int used = drain_mah - b.remain, lost = drain_percent - b.percent;
    if (!drain_from || *minutes < 10)
        return 0;
    if (b.full > 0 && b.remain > 0 && drain_mah > 0) {
        if (used < 15)
            return 0;
        *whole = b.full * *minutes / used;
        return (used * 100 + b.full / 2) / b.full;
    }
    if (lost < 2)
        return 0;
    *whole = *minutes * 100 / lost;
    return lost;
}

void drain_reset(void) { drain_from = 0; }
int load_minutes, load_stopped;

/* since the charger was plugged in */
static unsigned charge_from;
static int charge_percent, charge_mv, charge_seen, charge_bad; /* seen: the battery took current; bad: plugged in for long without */
#ifdef FAKE_CHARGER
#define CHARGE_WAIT 3000
#else
#define CHARGE_WAIT 180000
#endif

static void charge_sample(const Battery *b, unsigned t)
{
    if (!b->present || !b->plugged) {
        charge_from = 0;
        return;
    }
    if (!charge_from)
        charge_from = t ? t : 1, charge_percent = b->percent, charge_mv = b->mv;
    if (b->charging)
        charge_seen = 1, charge_bad = 0;
    else if (!charge_seen && b->percent >= 0 && b->percent < 90 && t - charge_from > CHARGE_WAIT) /* a nearly full one may rest */
        charge_bad = 1;
}

/* A charge that ended early: the gauge jumps to 100 %, but the voltage is that of a battery with less in it.
 * The curve is a PSP-3000 battery (1018 of 1200 mAh) running down with a quiet screen after a complete charge. */
static int early;
#ifdef FAKE_BATTERY
enum { REST_MS = 5000, LOW_MS = 2000 };
#else
enum { REST_MS = 300000, LOW_MS = 60000 }; /* the voltage falls for a few minutes after every charge */
#endif

static int usual_mv(int percent) /* from 80 % up */
{
    static const short mv[] = {3840, 3885, 3920, 3960, 4010};
    int i = (percent - 80) / 5, r = (percent - 80) % 5;
    return i >= 4 ? mv[4] : mv[i] + (mv[i + 1] - mv[i]) * r / 5;
}

static void early_sample(const Battery *b, unsigned t)
{
    static unsigned low_from;
    if (!b->present || b->plugged)
        early = 0;
    if (!drain_from || t - drain_from < REST_MS || b->percent < 80 || b->mv <= 0 || b->mv >= usual_mv(b->percent) - 60)
        low_from = 0;
    else if (!low_from)
        low_from = t ? t : 1;
    else if (t - low_from >= LOW_MS && !early) {
        early = 1;
        note("battery: %d mV at %d %%, usual %d: the last charge ended early or the battery is worn", b->mv, b->percent, usual_mv(b->percent));
    }
}

/* The other end: nearly empty by its voltage, but the gauge still promises a fifth or more. With a right gauge 3.50 V means 5 to 8 %;
 * a PSP-3000 that said 28 % and 53 minutes at 3.49 V was off 14 minutes later. Stays until the program ends: charging does not mend it. */
enum { EMPTY_MV = 3500, EMPTY_PERCENT = 20 };
static int late;

static void late_found(const Battery *b)
{
    if (late || !b->present || b->plugged || b->percent < EMPTY_PERCENT)
        return;
    late = 1;
    note("battery: %d mV at %d %%: nearly empty, the gauge reads too high", b->mv, b->percent);
}

static void late_sample(const Battery *b, unsigned t)
{
    static unsigned low_from;
    if (!b->present || b->plugged || b->percent < EMPTY_PERCENT || b->mv <= 0 || b->mv > EMPTY_MV)
        low_from = 0;
    else if (!low_from)
        low_from = t ? t : 1;
    else if (t - low_from >= LOW_MS)
        late_found(b);
}

/* A gauge that corrects itself in jumps: it does not know the charge. A PSP-3000 lost at most 2 points in a minute, in games too, with a
 * right gauge, and 7 to 10 with a wrong one (10 % to 0 % in 11 seconds). */
#ifdef FAKE_BATTERY
enum { JUMP_POINTS = 5, JUMP_SAMPLES = 13, JUMP_MS = 500 };
#else
enum { JUMP_POINTS = 5, JUMP_SAMPLES = 13, JUMP_MS = 5000 }; /* the first and the last of them are a minute apart */
#endif
static int jumpy;

static void jump_sample(const Battery *b, unsigned t)
{
    static signed char seen[JUMP_SAMPLES];
    static int count, twice;
    static unsigned last;
    static time_t clock;
    time_t c = sceKernelLibcTime(NULL);
    if (!b->present || b->plugged || b->charging || b->percent < 0 || t - last > 15000 || c - clock > 15) /* or a pause: the PSP slept */
        count = twice = 0;
    clock = c;
    if (jumpy || !b->present || b->plugged || b->charging || b->percent < 0 || (count && t - last < JUMP_MS))
        return;
    last = t;
    if (count == JUMP_SAMPLES)
        memmove(seen, seen + 1, --count);
    seen[count++] = b->percent > 100 ? 100 : b->percent;
    int top = 0;
    for (int i = 0; i < count; i++)
        if (seen[i] > top)
            top = seen[i];
    twice = top - b->percent >= JUMP_POINTS ? twice + 1 : 0; /* one odd reading does not count */
    if (twice == 2) {
        jumpy = 1;
        note("battery: the gauge fell from %d %% to %d %% within a minute, %d mV", top, b->percent, b->mv);
    }
}

enum { POINTS = 360 };
static struct { unsigned short mv, percent; } history[POINTS];
static int points;
#ifdef FAKE_BATTERY
#define FIRST_STEP 200
#else
#define FIRST_STEP 5000
#endif
static unsigned step_ms = FIRST_STEP, last_point, first_point;

Battery battery_read(void)
{
    Battery b;
    b.present = scePowerIsBatteryExist() > 0;
    b.charging = scePowerIsBatteryCharging() > 0;
    b.plugged = scePowerIsPowerOnline() > 0;
    b.percent = scePowerGetBatteryLifePercent();
    b.minutes = scePowerGetBatteryLifeTime();
    if (b.minutes < 0) /* an error code for a while after the charger was pulled */
        b.minutes = -1;
    b.mv = scePowerGetBatteryVolt();
    b.celsius = scePowerGetBatteryTemp();
    b.remain = scePowerGetBatteryRemainCapacity();
    b.full = scePowerGetBatteryFullCapacity();
#ifdef FAKE_BATTERY /* an emulator reports none of this */
    unsigned t = now_ms() / 100;
#ifdef FAKE_EMPTY /* nearly empty, but the gauge says 40 % */
    b = (Battery){1, 0, 0, 40, 100, 3560 - (int)t / 2, 28, 420, 1018};
    return b;
#endif
#ifdef FAKE_JUMP /* 28 %, then 20 % at once */
    b = (Battery){1, 0, 0, t < 40 ? 28 : 20, 53, 3560 - (int)t / 6, 30, 267 - (int)t / 4, 1018};
    return b;
#endif
#ifdef FAKE_EARLY /* full according to the gauge only */
    b = (Battery){1, 0, 0, 99 - (int)t / 200, 276, 3925 - (int)t / 6, 28, 1010 - (int)t * 187 / 600, 1018};
    return b;
#endif
#ifdef FAKE_CHARGER /* 1: charges, 2: does not */
    b = (Battery){1, FAKE_CHARGER == 1, 1, 40 + (int)t / 60, 0, 3800 + (int)t / 2, 33, 880, 1018};
    return b;
#endif
    b = (Battery){1, 0, 0, 87 - (int)t / 60, 312, 4050 - (int)t / 2 - (int)(t * 7 % 11), 31, 973 - (int)t * 187 / 600, 1018};
#endif
    return b;
}

void battery_note(const char *why)
{
    Battery b = battery_read();
    note("battery %s: t %u s, present %d charging %d plugged %d, %d %%, %d min, %d mV, %d C, remain %d mAh, full %d mAh", why, now_ms() / 1000,
         b.present, b.charging, b.plugged, b.percent, b.minutes, b.mv, b.celsius, b.remain, b.full);
}

/* a line in battery.csv every ten seconds, for a graph on a PC; run: counts the starts of the program that wrote one */
void battery_csv(const char *load, int fps)
{
    static unsigned last;
    static int run;
    unsigned t = now_ms();
    char path[240], s[200];
    if ((last && t - last < 10000) || battery_empty(3450)) /* no writing when the PSP may go off any moment */
        return;
    last = t ? t : 1;
    snprintf(path, sizeof path, "%sbattery.csv", folder);
    if (!run) {
        run = 1;
        SceUID f = sceIoOpen(path, PSP_O_RDONLY, 0777);
        if (f >= 0) { /* the last line begins with its run */
            if (sceIoLseek32(f, -(int)sizeof s + 1, PSP_SEEK_END) < 0)
                sceIoLseek32(f, 0, PSP_SEEK_SET);
            int n = sceIoRead(f, s, sizeof s - 1);
            sceIoClose(f);
            while (n > 0 && s[n - 1] == '\n')
                n--;
            s[n > 0 ? n : 0] = 0;
            char *line = strrchr(s, '\n');
            run = atoi(line ? line + 1 : s) + 1;
        }
    }
    SceUID f = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_APPEND, 0777);
    if (f < 0)
        return;
    Battery b = battery_read();
    int n = 0;
    if (sceIoLseek32(f, 0, PSP_SEEK_END) == 0)
        n = snprintf(s, sizeof s, "run,seconds,load,percent,millivolts,celsius,remaining_mah,full_mah,plugged_in,charging,pictures_per_second\n");
    n += snprintf(s + n, sizeof s - n, "%d,%u,%s,%d,%d,%d,%d,%d,%d,%d,%d\n", run, t / 1000, load, b.percent, b.mv, b.celsius, b.remain, b.full, b.plugged, b.charging, fps);
    sceIoWrite(f, s, n);
    sceIoClose(f);
}

/* The voltage, evened out over about twenty pictures; the gauge can be 30 points too high, the voltage cannot.
 * A PSP-3000 battery in a game: 3.55 V about 25 minutes before the end, 3.50 V about 10 minutes. */
static float even_mv;

int battery_empty(int limit_mv) { return even_mv > 0 && even_mv <= limit_mv; }

/* the game load stops at this voltage, before late_sample has seen it for a minute */
int battery_empty_in_game(void)
{
    if (!battery_empty(EMPTY_MV))
        return 0;
    Battery b = battery_read();
    late_found(&b);
    return 1;
}

void battery_sample(void)
{
    unsigned t = now_ms();
    Battery now = battery_read();
    if (!now.present || now.plugged || now.mv <= 0)
        even_mv = 0;
    else
        even_mv = even_mv > 0 ? even_mv + (now.mv - even_mv) * 0.05f : now.mv;
    jump_sample(&now, t);
    if (points && t - last_point < step_ms)
        return;
    Battery b = battery_read();
    charge_sample(&b, t);
    if (!b.present || b.plugged || b.charging || b.percent < 0)
        drain_from = 0;
    else if (!drain_from)
        drain_from = t, drain_percent = b.percent, drain_mah = b.remain;
    early_sample(&b, t);
    late_sample(&b, t);
    if (!b.present || b.mv <= 0 || b.percent < 0)
        return;
    if (points == POINTS) { /* full: every second point stays, half as often from here on */
        for (int i = 0; i < POINTS / 2; i++)
            history[i] = history[i * 2];
        points = POINTS / 2;
        step_ms *= 2;
    }
    if (!points)
        first_point = t;
    history[points].mv = b.mv;
    history[points++].percent = b.percent;
    last_point = t;
}

static void row(int y, const char *name, unsigned color, const char *value)
{
    gfx_text(F_BODY, 24, y, C_DIM, "%s", name);
    gfx_right(F_BOLD, 214, y, color, "%s", value);
}

static void graph(int x, int y, int w, int h)
{
    gfx_panel(x, y, w, h, 8, C_PANEL, C_LINE);
    gfx_text(F_SMALL, x + 12, y + 7, C_DIM, "%s", T("Voltage over time", "Zamana göre voltaj"));
    if (points < 2) {
        gfx_center(F_BODY, x + w / 2, y + h / 2 - 8, C_DIM, "%s", T("Collecting data...", "Veri toplanıyor..."));
        return;
    }
    int lo = 99999, hi = 0;
    for (int i = 0; i < points; i++) {
        if (history[i].mv < lo) lo = history[i].mv;
        if (history[i].mv > hi) hi = history[i].mv;
    }
    if (hi - lo < 200) { /* a quiet battery must not look like a storm */
        int mid = (hi + lo) / 2;
        lo = mid - 100, hi = mid + 100;
    }
    int gx = x + 38, gy = y + 28, gw = w - 50, gh = h - 50;
    for (int i = 0; i <= 2; i++) {
        int mv = hi - (hi - lo) * i / 2, ly = gy + gh * i / 2;
        gfx_rect(gx, ly, gw, 1, C_LINE);
        gfx_right(F_SMALL, gx - 5, ly - 7, C_DIM, "%d%s%02d", mv / 1000, T(".", ","), mv % 1000 / 10);
    }
    float px = 0, py = 0;
    for (int i = 0; i < points; i++) {
        float ax = gx + (float)gw * i / (points - 1), ay = gy + (float)gh * (hi - history[i].mv) / (hi - lo);
        if (i)
            gfx_line(px, py, ax, ay, 2, C_ACCENT);
        px = ax, py = ay;
    }
    gfx_disc(px, py, 3, C_TEXT);
    unsigned min = (last_point - first_point) / 60000;
    gfx_text(F_SMALL, gx, y + h - 18, C_DIM, "0");
    gfx_right(F_SMALL, gx + gw, y + h - 18, C_DIM, T("%u min", "%u dk"), min);
}

void page_battery(void)
{
    unsigned last = now_ms();
    char s[64];
    battery_note("page");
    while (!quit) {
        unsigned p = pressed();
        if (p & PSP_CTRL_CIRCLE)
            break;
        if (p & PSP_CTRL_TRIANGLE)
            page_load();
        if (p & PSP_CTRL_SQUARE)
            page_info(TEST_BATTERY);
        if (now_ms() - last > 60000) {
            last = now_ms();
            battery_note("watch");
        }
        battery_csv("light", 0);
        Battery b = battery_read();
        charge_sample(&b, now_ms()); /* every picture: the history alone looks only every few seconds */
        const char *none = T("not reported", "okunamadı");
        header(T("Battery", "Pil"));
        gfx_panel(12, 38, 214, 196, 8, C_PANEL, C_LINE);
        if (!b.present) {
            gfx_center(F_BODY, 119, 120, C_AMBER, "%s", T("No battery found", "Pil bulunamadı"));
        } else {
            if (b.percent >= 0) {
                gfx_text(F_BIG, 24, 44, C_TEXT, T("%d%%", "%%%d"), b.percent);
                gfx_bar(24, 74, 190, 8, b.percent, 100, b.percent > 20 ? C_GREEN : C_RED);
            } else
                gfx_text(F_BIG, 24, 44, C_AMBER, "?");
            gfx_right(F_BODY, 214, 52, C_DIM, "%s", b.charging ? T("charging", "şarj oluyor") : b.plugged ? T("plugged in", "adaptör takılı") : T("on battery", "pilden çalışıyor"));
            snprintf(s, sizeof s, T("%d h %02d min", "%d sa %02d dk"), b.minutes / 60, b.minutes % 60);
            row(90, T("Time left", "Kalan süre"), C_TEXT, !b.plugged && b.minutes > 0 ? s : "–");
            snprintf(s, sizeof s, "%d%s%02d V", b.mv / 1000, T(".", ","), b.mv % 1000 / 10);
            row(108, T("Voltage", "Voltaj"), b.mv > 0 ? C_TEXT : C_AMBER, b.mv > 0 ? s : none);
            snprintf(s, sizeof s, "%d °C", b.celsius);
            row(126, T("Temperature", "Sıcaklık"), b.celsius >= 45 ? C_RED : b.celsius > 0 ? C_TEXT : C_AMBER, b.celsius > 0 ? s : none);
            snprintf(s, sizeof s, "%d mAh", b.full);
            row(144, T("Full charge", "Tam kapasite"), b.full > 0 ? C_TEXT : C_AMBER, b.full > 0 ? s : none);
            gfx_rect(24, 167, 190, 1, C_LINE);
            if (b.full > 0) {
                int h = b.full * 100 / model->mah;
                State st = h >= 80 ? GOOD : h >= 60 ? WORN : FAULTY;
                gfx_text(F_BODY, 24, 174, C_DIM, "%s", T("Health", "Pil sağlığı"));
                gfx_right(F_BOLD, 214, 174, state_color(st), T("%d%%  %s", "%%%d  %s"), h, h > 110 ? T("bigger battery?", "büyük pil?") : h >= 80 ? T("good", "iyi") : h >= 60 ? T("worn", "yıpranmış") : T("badly worn", "çok yıpranmış"));
                gfx_bar(24, 194, 190, 6, h, 100, state_color(st));
            }
            gfx_text(F_SMALL, 24, 210, C_DIM, T("new: %d mAh (%s)", "yenisi: %d mAh (%s)"), model->mah, model->name);
        }
        graph(236, 38, 232, 146);
        int minutes, whole, lost = drain(&minutes, &whole);
        if (b.plugged && charge_from) {
            unsigned min = (now_ms() - charge_from) / 60000;
            gfx_text(F_SMALL, 240, 192, charge_bad ? C_RED : b.charging ? C_GREEN : C_TEXT, "%s", charge_bad ? T("Charger found, but it does not charge.", "Şarj aleti algılandı ama pil şarj olmuyor.") : b.charging ? T("Charger found, the battery is charging.", "Şarj aleti algılandı, pil şarj oluyor.") : b.percent >= 90 ? T("Charger found, the battery is nearly full.", "Şarj aleti algılandı, pil neredeyse dolu.") : T("Charger found, waiting for the charge...", "Şarj aleti algılandı, şarj bekleniyor..."));
            gfx_text(F_SMALL, 240, 206, C_TEXT, T("Since then: %u min, %+d%%, %+d mV", "O zamandan beri: %u dk, %%%+d, %+d mV"), min, b.percent - charge_percent, b.mv - charge_mv);
        } else if (load_stopped) {
            gfx_text(F_SMALL, 240, 192, C_AMBER, "%s", load_stopped == 1 ? T("The game load stopped: too hot.", "Oyun yükü durdu: PSP çok ısındı.") : T("The game load stopped: battery nearly empty.", "Oyun yükü durdu: pil bitmek üzere."));
            gfx_text(F_SMALL, 240, 206, C_AMBER, "%s", load_stopped == 1 ? T("Let the PSP cool down.", "PSP'nin soğumasını bekle.") : T("Switch the PSP off and charge it.", "PSP'yi kapat ve şarj et."));
        } else if (lost) {
            gfx_text(F_SMALL, 240, 192, C_TEXT, T("Lost %d%% in %d min without the charger.", "Şarj aletsiz %%%d düştü (%d dk)."), lost, minutes);
            gfx_text(F_SMALL, 240, 206, C_TEXT, T("A full charge at this load: about %d h %02d min", "Bu yükte dolu pil: yaklaşık %d sa %02d dk"), whole / 60, whole % 60);
        } else {
            gfx_text(F_SMALL, 240, 192, C_DIM, "%s", T("Leave this page open for an hour without the", "Bu sayfayı şarj aleti takılı değilken 1 saat"));
            gfx_text(F_SMALL, 240, 206, C_DIM, "%s", T("charger to time it. Plug it in to test charging.", "açık bırak. Şarj testi için şarj aletini tak."));
        }
        if (late)
            gfx_text(F_SMALL, 240, 220, C_RED, "%s", T("Gauge too high: nearly empty. Charge now.", "Gösterge yanlış: pil bitmek üzere, şarj et."));
        else if (jumpy)
            gfx_text(F_SMALL, 240, 220, C_AMBER, "%s", T("The percentage jumps: do not rely on it.", "Yüzde atlıyor: göstergeye güvenme."));
        else if (early)
            gfx_text(F_SMALL, 240, 220, C_AMBER, T("Low voltage for %d%%: charge incomplete?", "%%%d için voltaj düşük: şarj eksik mi?"), b.percent);
        else if (load_minutes)
            gfx_text(F_SMALL, 240, 220, C_GREEN, T("In games: about %d h %02d min", "Oyunda: yaklaşık %d sa %02d dk"), load_minutes / 60, load_minutes % 60);
        else
            gfx_text(F_SMALL, 240, 220, C_DIM, "%s", T("Capacity is what the battery itself reports.", "Kapasite, pilin kendi bildirdiği değerdir."));
        hint(hint(hint(12, B_CIRCLE, T("Back", "Geri")), B_TRIANGLE, T("Game load (3D, CPU, sound)", "Oyun yükü (3D, işlemci, ses)")), B_SQUARE, T("Good to know", "Bilgi"));
        show();
    }
    Battery b = battery_read();
    int h = b.full > 0 ? b.full * 100 / model->mah : 0, minutes, whole, lost = drain(&minutes, &whole);
    battery_note("page closed");
    if (lost)
        note("drain: %d %% in %d min, a full charge about %d min", lost, minutes, whole);
    if (!b.present || b.full <= 0)
        finish(TEST_BATTERY, UNFINISHED, "%s", T("capacity not reported", "kapasite okunamadı"));
    else
        finish(TEST_BATTERY, charge_bad || h < 60 ? FAULTY : h < 80 ? WORN : late || jumpy ? CHECK : GOOD, T("%d mAh, %d%% of new%s", "%d mAh (yeniye göre %%%d)%s"), b.full, h,
               charge_bad ? T(", does not charge", ", şarj olmuyor") : late ? T(", gauge too high", ", gösterge yanlış") : jumpy ? T(", percentage jumps", ", yüzde atlıyor") : early ? T(", charge incomplete?", ", şarj eksik mi?") : charge_seen ? T(", charging works", ", şarj çalışıyor") : "");
    note("charging: seen %d, refused %d", charge_seen, charge_bad);
    if (charge_bad)
        advise(TEST_BATTERY, T("The charger is found, but the battery takes no charge.", "Şarj aleti algılanıyor ama pil şarj olmuyor."), T("Clean the battery contacts, then try another charger or battery.", "Pil temaslarını temizle; sonra başka şarj aleti ya da pil dene."));
    else if (b.present && b.full > 0 && h < 60)
        advise(TEST_BATTERY, T("Much of the capacity is gone. A new battery is worth it.", "Kapasitenin çoğu gitmiş. Yeni bir pil almaya değer."), T("Take it out at once if it is swollen.", "Pil şişmişse hemen çıkar."));
    else if (b.present && b.full > 0 && h < 80)
        advise(TEST_BATTERY, T("Worn, but usable. Replace it when it runs out too soon.", "Yıpranmış ama kullanılır. Çabuk bitmeye başlarsa değiştir."), T("Take it out at once if it is swollen.", "Pil şişmişse hemen çıkar."));
    else if (late)
        advise(TEST_BATTERY, T("Nearly empty while the gauge still showed 20% or more.", "Gösterge %20 veya üstündeyken pil bitmek üzereydi."), T("Save early. \"Good to know\" tells how to set the gauge right.", "Erken kaydet. Göstergeyi düzeltmek için \"Bilgi\" sayfasına bak."));
    else if (jumpy)
        advise(TEST_BATTERY, T("The percentage fell in jumps: the gauge is wrong.", "Yüzde birden düştü: gösterge pili doğru okumuyor."), T("Save early. \"Good to know\" tells how to set the gauge right.", "Erken kaydet. Göstergeyi düzeltmek için \"Bilgi\" sayfasına bak."));
    else if (early)
        advise(TEST_BATTERY, T("Gauge too high: the PSP may go off without warning. Save often.", "Gösterge fazla sayıyor: PSP uyarmadan kapanabilir, sık kaydet."), T("Charge it with the PSP off. No better? The battery is worn.", "PSP kapalıyken şarj et. Yine böyleyse pil yıpranmıştır."));
}
