#ifndef APP_H
#define APP_H
#include <pspctrl.h>
#include <stdio.h>
#include "gfx.h"

#define VERSION "1.2.1"

extern int turkish;
#define T(en, tr) (turkish ? (tr) : (en))

enum { TEST_BATTERY, TEST_STRESS, TEST_CARD, TEST_UMD, TEST_WIFI, TEST_MIC, TEST_CONTROLS, TEST_SCREEN, TEST_SOUND, TESTS };
typedef enum { NOT_RUN, GOOD, WORN, FAULTY, UNFINISHED, ABSENT, CHECK } State; /* CHECK: usable, but something to look after */
typedef struct { State state; char detail[96]; const char *advice[2]; } Result; /* advice: two lines, "" for none */
extern Result result[TESTS];

typedef struct { const char *name; int mah, speakers, scan_lines, umd, wifi, mic; } Model;
extern const Model *model;
void find_model(void);
const char *test_name(int test);

extern volatile int quit;     /* HOME, Exit */
extern char folder[200];      /* the program's own folder, with a slash at the end; "" if unknown */
extern SceCtrlData pad;

void note(const char *fmt, ...) __attribute__((format(printf, 1, 2)));   /* a line in health.txt, always in English */
int fault_stays(int test, int part, State s);
void finish(int test, State s, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
void advise(int test, const char *first, const char *second);
unsigned pressed(void);       /* buttons that went down since the last call; also fills pad */
unsigned now_ms(void);
unsigned state_color(State s);
const char *state_name(State s);
void header(const char *title);
int hint(int x, int button, const char *what);   /* one entry of the bottom line; returns the place of the next */
void show(void);
void show_around(int top, int bottom);   /* leaves these rows to the graphics chip */
int ask(const char *title, const char *question, const char *more);  /* 1: no problem, 0: a problem */

typedef struct { int present, charging, plugged, percent, minutes, mv, celsius, remain, full; } Battery;
Battery battery_read(void);
void battery_note(const char *why);
int battery_empty_in_game(void);
int battery_empty(int limit_mv); /* on the battery and not above this voltage */
void battery_csv(const char *load, int fps);
void battery_sample(void);    /* called for every picture: keeps the history while any page is open */

int drain(int *minutes, int *whole);
void drain_reset(void);
extern int load_minutes;      /* a full charge in games, 0: not timed */
extern int load_stopped; /* why the last game load ended by itself; 1: hot, 2: battery */

void page_battery(void);
void page_load(void);
void page_stress(void);
void page_card(void);
void page_fill(void);
void fill_clean(void);
void page_umd(void);
void page_wifi(void);
void page_mic(void);
void page_controls(void);
void page_screen(void);
void page_sound(void);
void page_report(void);
int has_info(int test);
void page_info(int test);     /* background: why, and how to treat the part */
#endif
