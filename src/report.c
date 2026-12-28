/* The status report: what was measured, what a healthy PSP has, and what to do about it. It stays on the PSP. */
#include <pspkernel.h>
#include <string.h>
#include "app.h"

static void reference(int test, char *s, int n)
{
    switch (test) {
    case TEST_BATTERY: snprintf(s, n, T("new: %d mAh, good from %d", "yenisi: %d mAh, %d ve üstü iyi"), model->mah, model->mah * 80 / 100); break;
    case TEST_STRESS: snprintf(s, n, "%s", T("healthy: no errors at all", "sağlamı: hiç hata olmamalı")); break;
    case TEST_CARD: snprintf(s, n, "%s", T("fast card in a PSP-3000: ~16 read, ~15 write", "PSP-3000'de hızlı kart: ~16 okuma, ~15 yazma")); break;
    case TEST_UMD: snprintf(s, n, "%s", T("healthy: no errors, at most 1.37 MB/s", "sağlamı: hata yok, en çok 1,37 MB/s")); break;
    case TEST_WIFI: snprintf(s, n, "%s", T("near a router: at least one 2.4 GHz network", "modem yakınında: en az bir 2,4 GHz ağ")); break;
    case TEST_MIC: snprintf(s, n, "%s", T("healthy: clear voice, a little noise", "sağlamı: net ses, az hışırtı")); break;
    case TEST_CONTROLS: snprintf(s, n, "%s", T("ideal: 0; up to 20 is fine, from 50 damaged", "ideali: 0; 20'ye kadar iyi, 50 ve üstü bozuk")); break;
    case TEST_SCREEN: snprintf(s, n, "%s", T("healthy: even colours without odd dots", "sağlamı: eşit renk, farklı nokta yok")); break;
    default: snprintf(s, n, "%s", model->speakers == 1 ? T("this model has one speaker", "bu modelde tek hoparlör var") : T("healthy: even tone on both sides", "sağlamı: iki tarafta düz ses"));
    }
}

static int count(State s)
{
    int n = 0;
    for (int i = 0; i < TESTS; i++)
        n += result[i].state == s;
    return n;
}

static State verdict(char *s, int n)
{
    int bad = count(FAULTY), worn = count(WORN), good = count(GOOD), check = count(CHECK), left = TESTS - bad - worn - good - check - count(ABSENT);
    if (bad) {
        snprintf(s, n, T("Problems found: %d", "Sorun bulunan bölüm: %d"), bad);
        return FAULTY;
    }
    if (worn) {
        snprintf(s, n, "%s", T("Works, with signs of wear", "Çalışıyor, yıpranma belirtileri var"));
        return WORN;
    }
    if (check) {
        snprintf(s, n, "%s", T("Works, with something to check", "Çalışıyor, kontrol edilecek bir şey var"));
        return CHECK;
    }
    if (!good) {
        snprintf(s, n, "%s", T("No test finished yet", "Henüz tamamlanan test yok"));
        return NOT_RUN;
    }
    if (left) {
        snprintf(s, n, T("No problem so far, %d tests left", "Şimdiye kadar sorun yok, %d test kaldı"), left);
        return UNFINISHED;
    }
    snprintf(s, n, "%s", T("In good shape", "Durumu iyi"));
    return GOOD;
}

enum { ROWS = 6 };

static void results(int from)
{
    char s[96];
    State v = verdict(s, sizeof s);
    unsigned fw = sceKernelDevkitVersion();
    gfx_panel(12, 35, 456, 26, 8, C_PANEL2, state_color(v));
    gfx_text(F_BOLD, 24, 40, state_color(v), "%s", s);
    gfx_right(F_SMALL, 458, 41, C_TEXT, T("%s, firmware %u.%u%u", "%s, yazılım %u.%u%u"), model->name, fw >> 24, fw >> 16 & 255, fw >> 8 & 255);
    for (int i = from; i < TESTS && i < from + ROWS - 1; i++) {
        int y = 65 + (i - from) * 36;
        const Result *r = &result[i];
        int text = r->state && r->state != ABSENT;
        gfx_panel(12, y, 456, 33, 6, C_PANEL, C_LINE);
        gfx_disc(24, y + 16, 4, state_color(r->state));
        gfx_text(F_BOLD, 34, y + 8, C_TEXT, "%s", test_name(i));
        if (text)
            gfx_text(F_SMALL, 160, y + 3, C_DIM, "%s", r->detail);
        reference(i, s, sizeof s);
        if (r->state != ABSENT)
            gfx_text(F_SMALL, 160, y + (text ? 16 : 9), text ? RGB(112, 124, 152) : C_DIM, "%s", s);
        gfx_right(F_BODY, 460, y + 8, state_color(r->state), "%s", state_name(r->state));
    }
}

static int advices(void)
{
    int n = 0;
    for (int i = 0; i < TESTS; i++)
        n += result[i].advice[0][0] != 0;
    return n;
}

/* the next test after this one with advice and a background page, -1: none */
static int info_test(int last)
{
    for (int k = 1; k <= TESTS; k++) {
        int i = (last + k) % TESTS;
        if (result[i].advice[0][0] && has_info(i))
            return i;
    }
    return -1;
}

static void advice(int from)
{
    int n = 0;
    for (int i = 0; i < TESTS; i++)
        if (result[i].advice[0][0] && n++ >= from && n <= from + ROWS) {
            int y = 40 + (n - 1 - from) * 32;
            gfx_text(F_BOLD, 16, y, state_color(result[i].state), "%s", test_name(i));
            gfx_text(F_SMALL, 152, y + 1, C_TEXT, "%s", result[i].advice[0]);
            gfx_text(F_SMALL, 152, y + 15, C_TEXT, "%s", result[i].advice[1]);
        }
    if (!n)
        gfx_center(F_BODY, 240, 120, C_DIM, "%s", count(NOT_RUN) + count(UNFINISHED) ? T("Nothing to do so far. Finish the other tests first.", "Şimdilik yapılacak bir şey yok. Önce öteki testleri tamamla.") : T("Nothing to do: every test was fine.", "Yapılacak bir şey yok, bütün testler iyi."));
}

void page_report(void)
{
    enum { RESULT_PAGES = (TESTS + ROWS - 2) / (ROWS - 1) };
    int k = 0, last = TESTS - 1, pages = RESULT_PAGES + (advices() > ROWS ? 2 : 1);
    while (!quit) {
        unsigned p = pressed();
        if (p & PSP_CTRL_CIRCLE)
            break;
        if (p & (PSP_CTRL_CROSS | PSP_CTRL_RIGHT))
            k = (k + 1) % pages;
        if (p & PSP_CTRL_LEFT)
            k = (k + pages - 1) % pages;
        int more = k >= RESULT_PAGES ? info_test(last) : -1;
        if (more >= 0 && (p & PSP_CTRL_SQUARE))
            page_info(more), more = info_test(last = more);
        header(k >= RESULT_PAGES ? T("What to do", "Ne yapmalı") : T("Status report", "Durum raporu"));
        gfx_text(F_BODY, 200, 8, C_DIM, T("page %d of %d", "sayfa %d / %d"), k + 1, pages);
        if (k >= RESULT_PAGES)
            advice((k - RESULT_PAGES) * ROWS);
        else
            results(k * (ROWS - 1));
        int x = hint(hint(12, B_CIRCLE, T("Back", "Geri")), B_CROSS, k + 1 == RESULT_PAGES ? T("What to do", "Ne yapmalı") : k + 1 < pages ? T("Next page", "Sonraki sayfa") : T("First page", "İlk sayfa"));
        if (more >= 0) {
            char s[80];
            snprintf(s, sizeof s, T("%s: good to know", "%s: bilgi"), test_name(more));
            hint(x, B_SQUARE, s);
        } else
            gfx_right(F_SMALL, 468, 249, C_DIM, "%s", T("Stays on this PSP", "Bu PSP'de kalır"));
        show();
    }
}
