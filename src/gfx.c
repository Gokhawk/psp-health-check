#include <pspkernel.h>
#include <pspdisplay.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "gfx.h"
#include "font.h"

static unsigned canvas[STRIDE * SCREEN_H] __attribute__((aligned(64)));
static int back;

unsigned *gfx_vram(int n) { return (unsigned *)(0x44000000 + n * STRIDE * SCREEN_H * 4); }

/* a: 0..255 */
static inline void blend(unsigned *p, unsigned c, unsigned a)
{
    unsigned d = *p, rb = d & 0xff00ff, g = d & 0xff00;
    a += a >> 7; /* 0..256 */
    rb = (rb * (256 - a) + (c & 0xff00ff) * a) >> 8 & 0xff00ff;
    g = (g * (256 - a) + (c & 0xff00) * a) >> 8 & 0xff00;
    *p = 0xff000000 | rb | g;
}

static inline void cover(int x, int y, unsigned c, float a)
{
    if (a > 0 && x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H)
        blend(&canvas[y * STRIDE + x], c, a >= 1 ? 255 : (unsigned)(a * 255));
}

void gfx_pixel(int x, int y, unsigned color)
{
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H)
        canvas[y * STRIDE + x] = color;
}

void gfx_mix(int x, int y, unsigned color, unsigned alpha)
{
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H)
        blend(&canvas[y * STRIDE + x], color, alpha);
}

void gfx_rect(int x, int y, int w, int h, unsigned color)
{
    if (x < 0) w += x, x = 0;
    if (y < 0) h += y, y = 0;
    if (x + w > SCREEN_W) w = SCREEN_W - x;
    if (y + h > SCREEN_H) h = SCREEN_H - y;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            canvas[(y + j) * STRIDE + x + i] = color;
}

void gfx_fill(unsigned color) { gfx_rect(0, 0, SCREEN_W, SCREEN_H, color); }

void gfx_background(void)
{
    for (int y = 0; y < SCREEN_H; y++)
        gfx_rect(0, y, SCREEN_W, 1, RGB(14 + y * 8 / SCREEN_H, 18 + y * 11 / SCREEN_H, 32 + y * 20 / SCREEN_H));
}

void gfx_round(int x, int y, int w, int h, int r, unsigned color)
{
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    gfx_rect(x, y + r, w, h - 2 * r, color);
    gfx_rect(x + r, y, w - 2 * r, r, color);
    gfx_rect(x + r, y + h - r, w - 2 * r, r, color);
    for (int j = 0; j < r; j++)
        for (int i = 0; i < r; i++) {
            float dx = r - i - 0.5f, dy = r - j - 0.5f, a = r - sqrtf(dx * dx + dy * dy) + 0.5f;
            cover(x + i, y + j, color, a);
            cover(x + w - 1 - i, y + j, color, a);
            cover(x + i, y + h - 1 - j, color, a);
            cover(x + w - 1 - i, y + h - 1 - j, color, a);
        }
}

void gfx_panel(int x, int y, int w, int h, int r, unsigned fill, unsigned border)
{
    gfx_round(x, y, w, h, r, border);
    gfx_round(x + 1, y + 1, w - 2, h - 2, r - 1, fill);
}

void gfx_line(float x0, float y0, float x1, float y1, float width, unsigned color)
{
    float dx = x1 - x0, dy = y1 - y0, len = dx * dx + dy * dy, r = width / 2;
    int ax = (int)floorf(fminf(x0, x1) - r - 1), bx = (int)ceilf(fmaxf(x0, x1) + r + 1);
    int ay = (int)floorf(fminf(y0, y1) - r - 1), by = (int)ceilf(fmaxf(y0, y1) + r + 1);
    for (int y = ay; y <= by; y++)
        for (int x = ax; x <= bx; x++) {
            float px = x + 0.5f - x0, py = y + 0.5f - y0, t = len > 0 ? (px * dx + py * dy) / len : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            px -= t * dx, py -= t * dy;
            cover(x, y, color, r + 0.5f - sqrtf(px * px + py * py));
        }
}

void gfx_disc(float x, float y, float r, unsigned color) { gfx_line(x, y, x, y, r * 2, color); }

void gfx_ring(float cx, float cy, float r, float width, unsigned color)
{
    for (int y = (int)(cy - r - 2); y <= (int)(cy + r + 2); y++)
        for (int x = (int)(cx - r - 2); x <= (int)(cx + r + 2); x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            cover(x, y, color, width / 2 + 0.5f - fabsf(sqrtf(dx * dx + dy * dy) - r));
        }
}

void gfx_bar(int x, int y, int w, int h, int part, int all, unsigned color)
{
    if (part < 0) part = 0;
    if (part > all) part = all;
    gfx_round(x, y, w, h, h / 2, C_PANEL2);
    int f = all > 0 ? (int)((long long)w * part / all) : 0;
    if (f >= h)
        gfx_round(x, y, f, h, h / 2, color);
    else if (f > 0)
        gfx_round(x, y, h, h, h / 2, color);
}

/* next character of a UTF-8 string, 0 at the end */
static const Glyph *next(Font f, const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    unsigned c = *p;
    if (!c)
        return NULL;
    p++;
    if (c >= 0xe0 && p[0] && p[1])
        c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63), p += 2;
    else if (c >= 0xc0 && p[0])
        c = (c & 31) << 6 | (*p++ & 63);
    *s = (const char *)p;
    const Glyph *g = font[f];
    if (c >= 32 && c < 127)
        return &g[c - 32];
    for (int i = 95; i < GLYPHS; i++)
        if (g[i].code == c)
            return &g[i];
    return &g['?' - 32];
}

int gfx_width(Font f, const char *s)
{
    int w = 0;
    const Glyph *g;
    while ((g = next(f, &s)))
        w += g->advance;
    return w;
}

static int draw(Font f, int x, int y, unsigned color, const char *s)
{
    const Glyph *g;
    while ((g = next(f, &s))) {
        const unsigned char *a = font_alpha + g->offset;
        for (int j = 0; j < g->h; j++)
            for (int i = 0; i < g->w; i++, a++) {
                int px = x + g->x + i, py = y + g->y + j;
                if (*a && px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H)
                    blend(&canvas[py * STRIDE + px], color, *a);
            }
        x += g->advance;
    }
    return x;
}

#define FORMAT(s) char s[200]; va_list v; va_start(v, fmt); vsnprintf(s, sizeof s, fmt, v); va_end(v)

int gfx_text(Font f, int x, int y, unsigned color, const char *fmt, ...) { FORMAT(s); return draw(f, x, y, color, s); }
void gfx_center(Font f, int x, int y, unsigned color, const char *fmt, ...) { FORMAT(s); draw(f, x - gfx_width(f, s) / 2, y, color, s); }
void gfx_right(Font f, int x, int y, unsigned color, const char *fmt, ...) { FORMAT(s); draw(f, x - gfx_width(f, s), y, color, s); }

int gfx_button(Button b, int x, int y)
{
    float cx = x + 8, cy = y + 8;
    gfx_disc(cx, cy, 8, C_PANEL2);
    switch (b) {
    case B_CROSS:
        gfx_line(cx - 3, cy - 3, cx + 3, cy + 3, 1.6f, RGB(140, 180, 255));
        gfx_line(cx - 3, cy + 3, cx + 3, cy - 3, 1.6f, RGB(140, 180, 255));
        break;
    case B_CIRCLE:
        gfx_ring(cx, cy, 3.8f, 1.6f, RGB(255, 130, 130));
        break;
    case B_TRIANGLE:
        gfx_line(cx, cy - 4, cx + 4, cy + 3, 1.6f, RGB(110, 220, 170));
        gfx_line(cx + 4, cy + 3, cx - 4, cy + 3, 1.6f, RGB(110, 220, 170));
        gfx_line(cx - 4, cy + 3, cx, cy - 4, 1.6f, RGB(110, 220, 170));
        break;
    default:
        gfx_line(cx - 3, cy - 3, cx + 3, cy - 3, 1.6f, RGB(240, 150, 210));
        gfx_line(cx + 3, cy - 3, cx + 3, cy + 3, 1.6f, RGB(240, 150, 210));
        gfx_line(cx + 3, cy + 3, cx - 3, cy + 3, 1.6f, RGB(240, 150, 210));
        gfx_line(cx - 3, cy + 3, cx - 3, cy - 3, 1.6f, RGB(240, 150, 210));
    }
    return x + 16;
}

int gfx_back(void) { return back; }

/* the rows from top to bottom - 1 stay as the graphics chip drew them */
int gfx_show_around(int top, int bottom)
{
    memcpy(gfx_vram(back), canvas, top * STRIDE * 4); /* the target is uncached */
    memcpy(gfx_vram(back) + bottom * STRIDE, canvas + bottom * STRIDE, (SCREEN_H - bottom) * STRIDE * 4);
    /* NEXTFRAME: a real PSP refuses IMMEDIATE while another pixel format is latched, and the screen stays black */
    int e = sceDisplaySetFrameBuf((void *)((unsigned)gfx_vram(back) & 0x0fffffff), STRIDE, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
    sceDisplayWaitVblankStart();
    back ^= 1;
    return e;
}

int gfx_show(void) { return gfx_show_around(0, 0); }
