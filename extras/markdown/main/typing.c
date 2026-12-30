// MIT licence, see extras/LICENCE.txt.
// The letter keys come first, the owner's pick after typing with both on a kit (2026-12-30).
// Why tiles as well: moving a marker over a keyboard takes 3.9 presses for a character of this project's own Markdown files, the
// tiles take 2.0. Short codes on a few buttons are proven: H4-Writer (MacKenzie, Soukoreff, Helga, 2011,
// https://www.yorku.ca/mack/uist2011.html) needs 2.3 on four buttons, and people reached 20 words a minute with it.
#include "typing.h"

#include <string.h>

#define ENTER   '\n'
#define SHIFT   1
#define SYMBOLS 2

bool typing_grid = true;
static bool symbols, shortcuts, option, option_used;
static int first = -1, shift; // the tile that was pressed; shift 1 for one letter, 2 for all
static int row = 1, column = 4;
static uint32_t held, last, waiting;
static int64_t repeat;

// Six tiles of six, both in the order of `order`
static const uint32_t order[6] = {KIT_UP, KIT_LEFT, KIT_RIGHT, KIT_DOWN, KIT_B, KIT_A};
static const char tiles[2][6][7] = {
    {"abcdef", "ghijkl", "mnopqr", "stuvwx", "yz.,'-", {'#', '*', '?', ENTER, SHIFT, SYMBOLS, 0}},
    {"123456", "7890()", "[]_`>!", ":;/+=\"", "<$%&@|", {'{', '}', '\\', '^', '~', SYMBOLS, 0}},
};
static const char *const shortcut_names[6] = {"Heading", "Bold", "Italic", "To-do", "List", "More"};

#define ROWS 5
static const char grid[2][ROWS - 1][11] = {
    {"1234567890", "qwertyuiop", "asdfghjkl'", "zxcvbnm,.-"},
    {"1234567890", "!\"#$%&*()+", "/:;<=>?@[]", "\\^_`{|}~.,"},
};

void typing_begin(void)
{
    ui_release();
    held = last = waiting = 0;
    first = -1;
    shortcuts = option = false;
}

void typing_reset(void)
{
    typing_begin();
    symbols = false;
    shift = 0;
}

int typing_top(void)
{
    return typing_grid ? 142 : 154;
}

// Buttons as they are pressed, one after the other even when they overlap: fast thumbs do that. ui_keys() repeats every
// direction that is held, which here would type letters nobody wanted.
static uint32_t next_button(int64_t end, uint32_t repeats)
{
    while (!waiting)
    {
        const uint32_t now = plat_buttons();
        const bool steady = now == last;
        last = now;
        if (steady)
        {
            waiting = now & ~held;
            held = now;
            if (waiting)
                repeat = plat_ms() + 400;
            else if ((now & repeats) && plat_ms() >= repeat)
            {
                repeat = plat_ms() + 80;
                return now & repeats & -(now & repeats);
            }
            if (option && !(now & KIT_OPTION) && !waiting)
                return 0;
        }
        if (!waiting)
        {
            if (plat_ms() >= end)
                return 0;
            plat_delay(10);
        }
    }
    const uint32_t button = waiting & KIT_OPTION ? KIT_OPTION : waiting & -waiting; // held together with another: OPTION is first
    waiting &= ~button;
    return button;
}

static int give(char c, bool capital)
{
    if (c == SHIFT)
    {
        shift = (shift + 1) % 3;
        return TYPED_LOOK;
    }
    if (c == SYMBOLS)
    {
        symbols = !symbols;
        return TYPED_LOOK;
    }
    if (c >= 'a' && c <= 'z' && (shift == 2 || (shift == 1) != capital))
        c -= 32;
    if (shift == 1)
        shift = 0;
    if (c == ENTER || c == ' ')
        symbols = false;
    return c;
}

static int with_option(uint32_t button)
{
    option_used = true;
    switch (button)
    {
    case KIT_UP: return TYPED_UP;
    case KIT_DOWN: return TYPED_DOWN;
    case KIT_LEFT: return TYPED_LEFT;
    case KIT_RIGHT: return TYPED_RIGHT;
    case KIT_SELECT: return TYPED_BACK_WORD;
    case KIT_START: return TYPED_LINE_END;
    case KIT_B: return TYPED_WORD_LEFT;
    case KIT_MENU: return TYPED_MENU;
    default:
        shortcuts = true;
        first = -1;
        return TYPED_LOOK;
    }
}

int typing_next(int ms, bool capital)
{
    const int64_t end = plat_ms() + ms;
    while (true)
    {
        const uint32_t directions = KIT_UP | KIT_DOWN | KIT_LEFT | KIT_RIGHT;
        const uint32_t button = next_button(end, KIT_SELECT | (option || typing_grid ? directions : 0));
        if (option && !(held & KIT_OPTION) && !button)
        {
            option = false;
            return option_used ? TYPED_LOOK : TYPED_TAKE;
        }
        if (!button)
            return TYPED_NOTHING;
        if (button == KIT_OPTION)
        {
            option = true;
            option_used = false;
            shortcuts = false;
            return TYPED_LOOK;
        }
        if (shortcuts)
        {
            shortcuts = false;
            for (int i = 0; i < 6; i++)
                if (button == order[i])
                    return TYPED_HEADING + i;
            return TYPED_LOOK; // any other button: changed their mind
        }
        if (option && (held & KIT_OPTION))
            return with_option(button);
        if (button == KIT_MENU)
            return TYPED_MENU;
        if (button == KIT_START)
        {
            first = -1;
            return give(' ', capital);
        }
        if (button == KIT_SELECT)
        {
            const bool half = first >= 0;
            first = -1;
            return half ? TYPED_LOOK : TYPED_BACK;
        }
        if (typing_grid)
        {
            if (button == KIT_B)
                return TYPED_BACK;
            if (button == KIT_A)
                return give(row < ROWS - 1 ? grid[symbols][row][column] : column < 3 ? SHIFT : column < 7 ? SYMBOLS : ENTER, capital);
            if (button & (KIT_UP | KIT_DOWN))
                row = (row + (button == KIT_UP ? ROWS - 1 : 1)) % ROWS;
            else if (row == ROWS - 1) // three wide keys
                column = column < 3 ? (button == KIT_LEFT ? 8 : 4) : column < 7 ? (button == KIT_LEFT ? 1 : 8) : (button == KIT_LEFT ? 4 : 1);
            else
                column = (column + (button == KIT_LEFT ? 9 : 1)) % 10;
            return TYPED_LOOK;
        }
        for (int i = 0; i < 6; i++)
            if (button == order[i])
            {
                if (first < 0)
                {
                    first = i;
                    return TYPED_LOOK;
                }
                const char c = tiles[symbols][first][i];
                first = -1;
                return give(c, capital);
            }
    }
}

// ---- Drawing ----

static void middle(const ui_font_t *font, int x, int y, int width, int height, uint16_t color, const char *text)
{
    ui_text(font, x + (width - ui_width(font, text)) / 2, y + (height - ui_font_height(font)) / 2, color, text);
}

static const char *key_name(char c, bool upper, char *out)
{
    if (c == ENTER)
        return "Enter";
    if (c == SHIFT)
        return shift == 0 ? "Shift" : shift == 1 ? "Shift 1" : "SHIFT";
    if (c == SYMBOLS)
        return symbols ? "abc" : "123";
    out[0] = upper && c >= 'a' && c <= 'z' ? c - 32 : c;
    out[1] = 0;
    return out;
}

void typing_draw(bool capital)
{
    static const int left[6] = {47, 6, 88, 47, 172, 236}, top[6] = {157, 185, 185, 213, 206, 173};
    const bool upper = shift == 2 || (shift == 1) != capital;
    char text[12];
    ui_box(0, typing_top(), KIT_WIDTH, KIT_HEIGHT - typing_top(), ui_color.panel);
    if (option && !shortcuts)
    {
        static const char *const help[4][2] = {{"Arrows", "move the cursor"}, {"A", "Markdown shortcuts"}, {"B / START", "a word back / end of line"},
                                               {"SELECT", "delete a word"}};
        for (int i = 0; i < 4; i++)
        {
            ui_text(ui_font, 10, 157 + i * 20, ui_color.accent, help[i][0]);
            ui_text(ui_font, 96, 157 + i * 20, ui_color.text, help[i][1]);
        }
        return;
    }
    if (typing_grid && !shortcuts)
    {
        for (int r = 0; r < ROWS - 1; r++)
            for (int c = 0; c < 10; c++)
            {
                const bool marked = r == row && c == column;
                ui_box(6 + c * 31, 144 + r * 19, 29, 18, marked ? ui_color.mark : ui_color.back);
                middle(ui_font, 6 + c * 31, 144 + r * 19, 29, 18, marked ? ui_color.mark_text : ui_color.text, key_name(grid[symbols][r][c], upper, text));
            }
        const int at = column < 3 ? 0 : column < 7 ? 1 : 2;
        static const int x[3] = {6, 99, 223}, wide[3] = {91, 122, 91};
        static const char key[3] = {SHIFT, SYMBOLS, ENTER};
        for (int i = 0; i < 3; i++)
        {
            const bool marked = row == ROWS - 1 && i == at;
            ui_box(x[i], 220, wide[i], 18, marked ? ui_color.mark : ui_color.back);
            middle(ui_font, x[i], 220, wide[i], 18, marked ? ui_color.mark_text : ui_color.text, key_name(key[i], false, text));
        }
        return;
    }
    for (int i = 0; i < 6; i++)
    {
        const int width = 78, height = 25;
        const bool big = first >= 0 || shortcuts;
        ui_box(left[i], top[i], width, height, ui_color.back);
        ui_frame(left[i], top[i], width, height, big ? ui_color.accent : ui_color.dim);
        if (shortcuts)
            middle(ui_font, left[i], top[i], width, height, ui_color.text, shortcut_names[i]);
        else if (first >= 0)
        {
            const char *name = key_name(tiles[symbols][first][i], upper, text);
            middle(name[1] ? ui_font : ui_font_title, left[i], top[i], width, height, ui_color.accent, name);
        }
        else if (i == 5)
            middle(ui_font, left[i], top[i], width, height, ui_color.text, symbols ? "{ } \\ abc" : "#*? Enter");
        else
        {
            int x = left[i] + 5;
            for (int k = 0; k < 6; k++) // each letter in a column of its own
            {
                key_name(tiles[symbols][i][k], upper, text);
                ui_text(ui_font, x + (11 - ui_width(ui_font, text)) / 2, top[i] + (height - ui_font_height(ui_font)) / 2, ui_color.text, text);
                x += k == 2 ? 13 : 11;
            }
        }
    }
    ui_text(ui_font, 158, 208, ui_color.dim, "B");
    ui_text(ui_font, 222, 175, ui_color.dim, "A");
    if (shift && !shortcuts && first < 0)
        ui_text(ui_font, 236, 154, ui_color.accent, shift == 2 ? "SHIFT" : "Shift");
}
