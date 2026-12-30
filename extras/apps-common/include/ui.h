// What the extra apps in this repository share: the launcher's four looks, letters, lists, menus, files on the card.
// MIT licence, see extras/LICENCE.txt. Like extras/kit this holds no Retro-Go code; what it knows about the launcher
// are file names and settings (docs/lafvin/extra-apps.md).
#pragma once

#include <kit.h>
#include <time.h>

#define UI_VERSION 1

// ---- The kit, or a stand-in for it in the tests (plat_kit.c, plat_test.c) ----
#ifndef CARD
#define CARD "/sd"
#endif
#define APP_DATA CARD "/retro-go/app-data"
int64_t plat_ms(void);                  // since the start, never jumps
time_t plat_time(void);                 // the clock on the wall
int64_t plat_time_ms(void);             // the same in thousandths of a second
void plat_set_time(time_t now);
void plat_delay(int ms);
uint32_t plat_buttons(void);
void plat_show(const uint16_t *screen);
void plat_show_part(const uint16_t *screen, int x, int y, int width, int height); // the rest stays as it was sent
void plat_light(int percent);
void plat_sound(const int16_t *samples, size_t frames, int volume);
bool plat_card_space(uint64_t *total, uint64_t *free);
void *plat_alloc(size_t size);          // main memory (PSRAM), zeroed
void plat_restart(void);

// ---- Look ----
enum {LOOK_CLASSIC, LOOK_WHEEL, LOOK_TERMINAL, LOOK_NEON};
typedef struct {uint16_t back, panel, text, dim, title, accent, mark, mark_text;} ui_colors_t;
extern ui_colors_t ui_color;
extern int ui_look, ui_volume, ui_light; // from the launcher's settings
extern uint16_t *ui_screen;

typedef struct {const uint8_t *data;} ui_font_t;
extern const ui_font_t *ui_font, *ui_font_title; // of the look
#define UI_FONT(name) extern const uint8_t _binary_##name##_fnt_start[]; static const ui_font_t font_##name = {_binary_##name##_fnt_start}

int ui_font_height(const ui_font_t *font);
int ui_font_ascent(const ui_font_t *font);
uint32_t ui_utf8(const char **text);    // the next character, never reads past a 0
int ui_char_width(const ui_font_t *font, uint32_t code);
int ui_char(const ui_font_t *font, int x, int y, uint16_t color, uint32_t code);    // returns the x behind it
int ui_width(const ui_font_t *font, const char *text);
int ui_text(const ui_font_t *font, int x, int y, uint16_t color, const char *text); // y is the top of the line
int ui_text_fit(const ui_font_t *font, int x, int y, int width, uint16_t color, const char *text); // cut with "..."
int ui_text_wrap(const ui_font_t *font, int x, int y, int width, uint16_t color, const char *text); // returns the y behind it
void ui_box(int x, int y, int width, int height, uint16_t color);
void ui_frame(int x, int y, int width, int height, uint16_t color);
uint16_t ui_mix(uint16_t a, uint16_t b, int part); // part of b, 0 to 15

// ---- Screens ----
#define UI_TOP    28    // first line below the header
#define UI_BOTTOM 220   // the footer begins here
bool ui_init(void);     // false: not enough memory
void ui_exit(void);     // back to the launcher, with the time saved for it
void ui_page(const char *title, const char *right, const char *footer);
void ui_present(void);

// Waits for a button for up to `ms` (-1: for ever). Directions repeat while held. 0 when the time is up.
// ui_idle runs meanwhile, about 50 times a second. When it returns true, ui_keys gives UI_BREAK and every menu closes,
// until ui_idle returns false.
#define UI_BREAK 0x80000000u
extern bool (*ui_idle)(void);
uint32_t ui_keys(int ms);
void ui_release(void);  // waits until no button is held

// These draw over the page and put it back. -1 when left with B, MENU or UI_BREAK.
int ui_menu(const char *title, const char *const *items, int count, int selected);
// A menu with settings in it: bit n of `settings` is set for a row whose value changes in place. There LEFT, RIGHT and A
// return the row with *step -1, 1 or 2 (A: on, and round at the end); every other choice has step 0. After a step the
// caller changes the value, draws its page without ui_present(), and opens the menu again: to the player it never closed.
int ui_menu_set(const char *title, const char *const *items, int count, int selected, uint32_t settings, int *step);
int ui_turn(int value, int count, int step);    // the next of `count` choices, for such a step
void ui_change_light(int step);                 // the screen's light, 4 to 100 %; stops at the ends except on A
bool ui_ask(const char *title, const char *text, const char *yes); // starts on "No"
void ui_tell(const char *title, const char *text);
void ui_busy(const char *what, int percent); // percent -1: no bar

// A page that is a list. draw() gets one row; returns when a button other than a direction is pressed.
typedef void (*ui_row_t)(int row, int x, int y, int width, bool marked, void *arg);
uint32_t ui_list(const char *title, const char *right, const char *footer, int count, int *row, ui_row_t draw, void *arg);
#define UI_ROW_HEIGHT 24

// ---- Card ----
// Whole files. A save is written beside the old file first, so a power cut leaves the old or the new one, never half.
char *card_load(const char *path, size_t *size, size_t max); // with a 0 behind it; NULL when missing, empty or longer than max; free() it
bool card_save(const char *path, const void *data, size_t size);
bool card_folders(const char *path);    // makes every missing folder
bool card_exists(const char *path);
// Many short texts, kept in main memory: small pieces from malloc() would come out of the scarce fast memory
typedef struct {char *data; size_t used, size;} pool_t;
char *pool_copy(pool_t *pool, const char *text); // NULL when it is full
// One value out of a settings file of the launcher ("Key": value) or of an app (key=value, one on a line)
bool json_value(const char *json, const char *key, char *out, size_t size);
int cfg_int(const char *cfg, const char *key, int missing);
