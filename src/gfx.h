/* Software drawing into a buffer in main memory, shown with gfx_show(). */
#ifndef GFX_H
#define GFX_H

#define SCREEN_W 480
#define SCREEN_H 272
#define STRIDE   512

#define RGB(r, g, b) (0xff000000u | (unsigned)(b) << 16 | (g) << 8 | (r))

#define C_TEXT   RGB(236, 240, 248)
#define C_DIM    RGB(150, 162, 188)
#define C_PANEL  RGB(30, 39, 62)
#define C_PANEL2 RGB(44, 56, 86)
#define C_LINE   RGB(58, 72, 108)
#define C_ACCENT RGB(88, 166, 255)
#define C_GREEN  RGB(82, 208, 130)
#define C_AMBER  RGB(255, 190, 84)
#define C_RED    RGB(255, 112, 112)

typedef enum { F_SMALL, F_BODY, F_BOLD, F_BIG } Font;
typedef enum { B_CROSS, B_CIRCLE, B_TRIANGLE, B_SQUARE } Button;

unsigned *gfx_vram(int n);           /* uncached address of screen-sized block n */
void gfx_background(void);
void gfx_fill(unsigned color);       /* the whole screen in one plain colour */
void gfx_pixel(int x, int y, unsigned color);
void gfx_mix(int x, int y, unsigned color, unsigned alpha);   /* alpha: 0..255 */
void gfx_rect(int x, int y, int w, int h, unsigned color);
void gfx_round(int x, int y, int w, int h, int r, unsigned color);
void gfx_panel(int x, int y, int w, int h, int r, unsigned fill, unsigned border);
void gfx_line(float x0, float y0, float x1, float y1, float width, unsigned color);
void gfx_disc(float x, float y, float r, unsigned color);
void gfx_ring(float x, float y, float r, float width, unsigned color);
void gfx_bar(int x, int y, int w, int h, int part, int all, unsigned color);
int gfx_width(Font f, const char *s);
int gfx_text(Font f, int x, int y, unsigned color, const char *fmt, ...) __attribute__((format(printf, 5, 6)));   /* y: top of the line; returns the end */
void gfx_center(Font f, int x, int y, unsigned color, const char *fmt, ...) __attribute__((format(printf, 5, 6)));
void gfx_right(Font f, int x, int y, unsigned color, const char *fmt, ...) __attribute__((format(printf, 5, 6)));
int gfx_button(Button b, int x, int y);                     /* 16 x 16 picture of a button; returns the end */
int gfx_show(void);                                         /* waits for the next picture; <0: the display refused it */
int gfx_show_around(int top, int bottom);                   /* the same, but leaves these rows to the graphics chip */
int gfx_back(void);                                         /* the block (gfx_vram) of the next picture */

#endif
