// Letters, looks, menus and lists for the extra apps. MIT licence, see extras/LICENCE.txt.
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

UI_FONT(text);
UI_FONT(title);
UI_FONT(mono);

ui_colors_t ui_color;
int ui_look = LOOK_WHEEL, ui_volume = 50, ui_light = 80;
uint16_t *ui_screen;
const ui_font_t *ui_font = &font_text, *ui_font_title = &font_title;
bool (*ui_idle)(void);

static uint16_t *behind; // the page while a box is open over it

// The colours of the launcher's menus in each look, so that an app belongs to it
static const ui_colors_t colors[] = {
    [LOOK_CLASSIC] = {KIT_RGB(0, 0, 0), KIT_RGB(0, 0, 128), KIT_RGB(255, 255, 255), KIT_RGB(140, 140, 150), KIT_RGB(255, 255, 255),
                      KIT_RGB(120, 170, 255), KIT_RGB(255, 255, 255), KIT_RGB(0, 0, 128)},
    [LOOK_WHEEL] = {KIT_RGB(14, 14, 14), KIT_RGB(28, 28, 28), KIT_RGB(244, 241, 234), KIT_RGB(130, 130, 130), KIT_RGB(255, 204, 51),
                    KIT_RGB(255, 204, 51), KIT_RGB(255, 204, 51), KIT_RGB(20, 20, 20)},
    [LOOK_TERMINAL] = {KIT_RGB(0, 0, 0), KIT_RGB(0, 0, 0), KIT_RGB(255, 255, 255), KIT_RGB(130, 130, 130), KIT_RGB(255, 85, 255),
                       KIT_RGB(85, 255, 255), KIT_RGB(255, 85, 255), KIT_RGB(0, 0, 0)},
    [LOOK_NEON] = {KIT_RGB(12, 4, 32), KIT_RGB(28, 12, 60), KIT_RGB(224, 200, 255), KIT_RGB(140, 116, 176), KIT_RGB(90, 250, 255),
                   KIT_RGB(90, 250, 255), KIT_RGB(255, 40, 180), KIT_RGB(255, 255, 255)},
};

// ---- Letters. The files are made and described by tools/lafvin/make_app_fonts.py ----

static const uint8_t *find(const ui_font_t *font, uint32_t code)
{
    int low = 0, high = (font->data[6] | font->data[7] << 8) - 1;
    while (low <= high)
    {
        const int middle = (low + high) / 2;
        const uint8_t *glyph = font->data + 8 + middle * 12;
        const uint32_t here = glyph[0] | glyph[1] << 8;
        if (here == code)
            return glyph;
        if (here < code)
            low = middle + 1;
        else
            high = middle - 1;
    }
    return code == '?' ? NULL : find(font, '?');
}

int ui_font_height(const ui_font_t *font)
{
    return font->data[4];
}

int ui_font_ascent(const ui_font_t *font)
{
    return font->data[5];
}

uint32_t ui_utf8(const char **text)
{
    const uint8_t *in = (const uint8_t *)*text;
    uint32_t code = in[0];
    int more = code < 0x80 ? 0 : code >= 0xC2 && code < 0xE0 ? 1 : code >= 0xE0 && code < 0xF0 ? 2 : code >= 0xF0 && code < 0xF5 ? 3 : -1;
    if (more > 0)
        code &= 0x3F >> more;
    for (int i = 1; i <= more; i++)
    {
        if ((in[i] & 0xC0) != 0x80)
            more = -1; // a 0 ends up here too
        else
            code = code << 6 | (in[i] & 0x3F);
    }
    *text += more < 0 ? 1 : more + 1;
    return more < 0 ? 0xFFFD : code;
}

int ui_char_width(const ui_font_t *font, uint32_t code)
{
    const uint8_t *glyph = find(font, code);
    return glyph ? glyph[6] : 0;
}

uint16_t ui_mix(uint16_t a, uint16_t b, int part)
{
    // All three colours at once, spread out so that they can't run into each other
    const uint32_t wide_a = (a | (uint32_t)a << 16) & 0x07E0F81F, wide_b = (b | (uint32_t)b << 16) & 0x07E0F81F;
    const uint32_t level = part * 32 / 15;
    const uint32_t mixed = (wide_a * (32 - level) + wide_b * level) >> 5 & 0x07E0F81F;
    return mixed | mixed >> 16;
}

int ui_char(const ui_font_t *font, int x, int y, uint16_t color, uint32_t code)
{
    const uint8_t *glyph = find(font, code);
    if (!glyph)
        return x;
    const int left = x + (int8_t)glyph[2], top = y + glyph[3], width = glyph[4], height = glyph[5];
    const uint32_t offset = glyph[8] | glyph[9] << 8 | (uint32_t)glyph[10] << 16;
    const uint8_t *row = font->data + 8 + (font->data[6] | font->data[7] << 8) * 12 + offset;
    for (int line = 0; line < height; line++, row += (width + 1) / 2)
    {
        if (top + line < 0 || top + line >= KIT_HEIGHT)
            continue;
        uint16_t *out = ui_screen + (top + line) * KIT_WIDTH;
        for (int i = 0; i < width; i++)
        {
            const int part = i & 1 ? row[i / 2] & 15 : row[i / 2] >> 4;
            if (part && left + i >= 0 && left + i < KIT_WIDTH)
                out[left + i] = part == 15 ? color : ui_mix(out[left + i], color, part);
        }
    }
    return x + glyph[6];
}

int ui_width(const ui_font_t *font, const char *text)
{
    int width = 0;
    while (*text)
        width += ui_char_width(font, ui_utf8(&text));
    return width;
}

int ui_text(const ui_font_t *font, int x, int y, uint16_t color, const char *text)
{
    while (*text)
        x = ui_char(font, x, y, color, ui_utf8(&text));
    return x;
}

int ui_text_fit(const ui_font_t *font, int x, int y, int width, uint16_t color, const char *text)
{
    if (ui_width(font, text) <= width)
        return ui_text(font, x, y, color, text);
    const int end = x + width - ui_char_width(font, 0x2026);
    while (*text)
    {
        const uint32_t code = ui_utf8(&text);
        if (x + ui_char_width(font, code) > end)
            break;
        x = ui_char(font, x, y, color, code);
    }
    return ui_char(font, x, y, color, 0x2026);
}

// Draws when color >= 0
static int wrapped(const ui_font_t *font, int x, int y, int width, int color, const char *text)
{
    while (*text)
    {
        const char *end = text, *space = NULL, *next = text;
        int used = 0;
        while (*next && *next != '\n')
        {
            end = next;
            const uint32_t code = ui_utf8(&next);
            if (code == ' ')
                space = end;
            used += ui_char_width(font, code);
            if (used > width && end > text)
                break;
            end = next;
        }
        if (*end && *end != '\n' && space)
            end = space;
        int at = x;
        while (text < end)
        {
            const uint32_t code = ui_utf8(&text);
            if (color >= 0)
                at = ui_char(font, at, y, color, code);
        }
        if (*text == ' ' || *text == '\n')
            text++;
        y += ui_font_height(font);
    }
    return y;
}

int ui_text_wrap(const ui_font_t *font, int x, int y, int width, uint16_t color, const char *text)
{
    return wrapped(font, x, y, width, color, text);
}

void ui_box(int x, int y, int width, int height, uint16_t color)
{
    kit_fill(ui_screen, x, y, width, height, color);
}

void ui_frame(int x, int y, int width, int height, uint16_t color)
{
    ui_box(x, y, width, 1, color);
    ui_box(x, y + height - 1, width, 1, color);
    ui_box(x, y, 1, height, color);
    ui_box(x + width - 1, y, 1, height, color);
}

// ---- Start and end ----

bool ui_init(void)
{
    ui_screen = plat_alloc(KIT_WIDTH * KIT_HEIGHT * 2);
    behind = plat_alloc(KIT_WIDTH * KIT_HEIGHT * 2);
    if (!ui_screen || !behind)
        return false;

    char value[64], zone[64] = "EST+5"; // the launcher's own zone when none was chosen
    char *settings = card_load(CARD "/retro-go/config/global.json", NULL, 64 * 1024);
    if (settings && json_value(settings, "Look", value, sizeof(value)) && atoi(value) >= 0 && atoi(value) <= LOOK_NEON)
        ui_look = atoi(value);
    if (settings && json_value(settings, "Volume", value, sizeof(value)) && atoi(value) >= 0 && atoi(value) <= 100)
        ui_volume = atoi(value);
    if (settings && json_value(settings, "DispBacklight", value, sizeof(value)) && atoi(value) >= 1 && atoi(value) <= 100)
        ui_light = atoi(value);
    if (settings)
        json_value(settings, "Timezone", zone, sizeof(zone));
    free(settings);
    setenv("TZ", zone, 1);
    tzset();

    ui_color = colors[ui_look];
    if (ui_look == LOOK_TERMINAL)
        ui_font = ui_font_title = &font_mono;
    plat_light(ui_light);
    ui_release(); // the button that started the app
    return true;
}

void ui_exit(void)
{
    // The launcher takes the time from this file when it starts. Without this its clock would go back to when the app began.
    const int64_t now = plat_time();
    if (kit_card_ready() && card_exists(CARD "/retro-go/cache"))
        card_save(CARD "/retro-go/cache/clock.bin", &now, sizeof(now));
    plat_restart();
}

// ---- Pages ----

void ui_page(const char *title, const char *right, const char *footer)
{
    ui_box(0, 0, KIT_WIDTH, KIT_HEIGHT, ui_color.back);
    int end = KIT_WIDTH - 8;
    if (right && *right)
    {
        end -= ui_width(ui_font, right);
        ui_text(ui_font, end, 13 - ui_font_height(ui_font) / 2, ui_color.dim, right);
        end -= 8;
    }
    ui_text_fit(ui_font_title, 8, 13 - ui_font_height(ui_font_title) / 2, end - 8, ui_color.title, title);
    ui_box(0, UI_TOP - 3, KIT_WIDTH, 1, ui_look == LOOK_NEON ? ui_color.mark : ui_color.accent);
    if (footer)
    {
        ui_box(0, UI_BOTTOM, KIT_WIDTH, KIT_HEIGHT - UI_BOTTOM, ui_color.panel);
        ui_text_fit(ui_font, 8, UI_BOTTOM + (KIT_HEIGHT - UI_BOTTOM - ui_font_height(ui_font)) / 2, KIT_WIDTH - 16, ui_color.dim, footer);
    }
}

void ui_present(void)
{
    plat_show(ui_screen);
}

uint32_t ui_keys(int ms)
{
    static uint32_t held, last;
    static int64_t repeat;
    const int64_t end = plat_ms() + ms;
    const uint32_t directions = KIT_UP | KIT_DOWN | KIT_LEFT | KIT_RIGHT;
    while (true)
    {
        if (ui_idle && ui_idle())
            return UI_BREAK;
        const uint32_t now = plat_buttons();
        const bool steady = now == last; // the same twice, 10 ms apart: a contact that bounces is not
        last = now;
        if (steady)
        {
            const uint32_t pressed = now & ~held;
            held = now;
            if (pressed)
            {
                repeat = plat_ms() + 400;
                return pressed;
            }
            if ((now & directions) && plat_ms() >= repeat)
            {
                repeat = plat_ms() + 80;
                return now & directions;
            }
        }
        if (ms >= 0 && plat_ms() >= end)
            return 0;
        plat_delay(10);
    }
}

void ui_release(void)
{
    for (int quiet = 0; quiet < 3; plat_delay(10))
        quiet = plat_buttons() ? 0 : quiet + 1;
}

// ---- Boxes over a page ----

static void keep_page(void)
{
    memcpy(behind, ui_screen, KIT_WIDTH * KIT_HEIGHT * 2);
}

static void put_back(void)
{
    memcpy(ui_screen, behind, KIT_WIDTH * KIT_HEIGHT * 2);
    ui_present();
}

static void panel(int x, int y, int width, int height)
{
    ui_box(x, y, width, height, ui_color.panel);
    ui_frame(x, y, width, height, ui_color.accent);
}

int ui_turn(int value, int count, int step)
{
    return (value + (step < 0 ? count - 1 : 1)) % count;
}

void ui_change_light(int step)
{
    if (step < 0)
        ui_light = ui_light > 10 ? (ui_light - 1) / 10 * 10 : 4;
    else if (ui_light < 100)
        ui_light = ui_light / 10 * 10 + 10;
    else if (step > 1)
        ui_light = 10;
    plat_light(ui_light);
}

int ui_menu(const char *title, const char *const *items, int count, int selected)
{
    int step;
    return ui_menu_set(title, items, count, selected, 0, &step);
}

int ui_menu_set(const char *title, const char *const *items, int count, int selected, uint32_t settings, int *step)
{
    const int line = ui_font_height(ui_font) + 4, most = 200 / line - 1, shown = count < most ? count : most;
    static int kept; // the width before a step, so that the box doesn't jump with the length of a value
    int width = ui_width(ui_font_title, title) + 24, first = 0, result = -1;
    for (int i = 0; i < count; i++)
    {
        const int wanted = ui_width(ui_font, items[i]) + (settings >> i & 1 ? 64 : 32);
        if (wanted > width)
            width = wanted;
    }
    if (width < 160)
        width = 160;
    if (width > 304)
        width = 304;
    if (width < kept)
        width = kept;
    kept = 0;
    const int height = (shown + 1) * line + 14, x = (KIT_WIDTH - width) / 2, y = (KIT_HEIGHT - height) / 2;

    *step = 0;
    keep_page();
    if (selected < 0 || selected >= count)
        selected = 0;
    while (true)
    {
        if (selected < first)
            first = selected;
        if (selected >= first + shown)
            first = selected - shown + 1;
        panel(x, y, width, height);
        ui_text_fit(ui_font_title, x + 12, y + 4, width - 24, ui_color.title, title);
        for (int i = 0; i < shown; i++)
        {
            const bool marked = first + i == selected, setting = settings >> (first + i) & 1;
            const int top = y + 8 + (i + 1) * line;
            if (marked)
                ui_box(x + 4, top, width - 8, line, ui_color.mark);
            ui_text_fit(ui_font, x + 12, top + 2, width - (setting ? 56 : 24), marked ? ui_color.mark_text : ui_color.text, items[first + i]);
            if (marked && setting)
                ui_text(ui_font, x + width - 12 - ui_width(ui_font, "< >"), top + 2, ui_color.mark_text, "< >");
        }
        if (first > 0)
            ui_text(ui_font, x + width - 14, y + 6, ui_color.dim, "-");
        if (first + shown < count)
            ui_text(ui_font, x + width - 14, y + height - 18, ui_color.dim, "+");
        ui_present();
        const uint32_t keys = ui_keys(-1);
        if (keys & KIT_UP)
            selected = (selected + count - 1) % count;
        else if (keys & KIT_DOWN)
            selected = (selected + 1) % count;
        else if (settings >> selected & 1 && keys & (KIT_LEFT | KIT_RIGHT | KIT_A))
        {
            kept = width;
            *step = keys & KIT_LEFT ? -1 : keys & KIT_RIGHT ? 1 : 2;
            memcpy(ui_screen, behind, KIT_WIDTH * KIT_HEIGHT * 2); // not shown: the menu comes back at once
            return selected;
        }
        else if (keys & KIT_LEFT)
            selected = selected > shown ? selected - shown : 0;
        else if (keys & KIT_RIGHT)
            selected = selected + shown < count ? selected + shown : count - 1;
        else if (keys & KIT_A)
        {
            result = selected;
            break;
        }
        else if (keys & (KIT_B | KIT_MENU | UI_BREAK))
            break;
    }
    put_back();
    return result;
}

static bool message(const char *title, const char *text, const char *yes)
{
    const int width = 280, x = (KIT_WIDTH - width) / 2, line = ui_font_height(ui_font) + 4;
    const int text_height = wrapped(ui_font, 0, 0, width - 24, -1, text), rows = yes ? 2 : 1;
    const int height = ui_font_height(ui_font_title) + 8 + text_height + 8 + rows * line + 6, y = (KIT_HEIGHT - height) / 2;
    int selected = rows - 1;
    bool result = false;
    keep_page();
    while (true)
    {
        const char *const answers[] = {yes ? yes : "OK", "No"};
        panel(x, y, width, height);
        ui_text_fit(ui_font_title, x + 12, y + 4, width - 24, ui_color.title, title);
        int top = ui_text_wrap(ui_font, x + 12, y + 8 + ui_font_height(ui_font_title), width - 24, ui_color.text, text) + 6;
        for (int i = 0; i < rows; i++, top += line)
        {
            if (i == selected)
                ui_box(x + 4, top, width - 8, line, ui_color.mark);
            ui_text(ui_font, x + 12, top + 2, i == selected ? ui_color.mark_text : ui_color.text, answers[i]);
        }
        ui_present();
        const uint32_t keys = ui_keys(-1);
        if (keys & (KIT_UP | KIT_DOWN))
            selected = rows - 1 - selected;
        else if (keys & KIT_A)
        {
            result = yes && selected == 0;
            break;
        }
        else if (keys & (KIT_B | KIT_MENU | UI_BREAK))
            break;
    }
    put_back();
    return result;
}

bool ui_ask(const char *title, const char *text, const char *yes)
{
    return message(title, text, yes);
}

void ui_tell(const char *title, const char *text)
{
    message(title, text, NULL);
}

void ui_busy(const char *what, int percent)
{
    const int width = 240, height = 56, x = (KIT_WIDTH - width) / 2, y = (KIT_HEIGHT - height) / 2;
    panel(x, y, width, height);
    ui_text_fit(ui_font, x + 12, y + 8, width - 24, ui_color.text, what);
    if (percent >= 0)
    {
        ui_frame(x + 12, y + 34, width - 24, 10, ui_color.dim);
        ui_box(x + 14, y + 36, (width - 28) * (percent > 100 ? 100 : percent) / 100, 6, ui_color.accent);
    }
    ui_present();
}

uint32_t ui_list(const char *title, const char *right, const char *footer, int count, int *row, ui_row_t draw, void *arg)
{
    const int shown = (UI_BOTTOM - UI_TOP) / UI_ROW_HEIGHT;
    while (true)
    {
        *row = *row >= count ? count - 1 : *row;
        *row = *row < 0 ? 0 : *row;
        int first = *row - shown / 2;
        first = first > count - shown ? count - shown : first;
        first = first < 0 ? 0 : first;

        ui_page(title, right, footer);
        for (int i = first; i < count && i < first + shown; i++)
        {
            const int y = UI_TOP + (i - first) * UI_ROW_HEIGHT;
            if (i == *row)
                ui_box(4, y, KIT_WIDTH - 14, UI_ROW_HEIGHT - 1, ui_color.mark);
            draw(i, 10, y + (UI_ROW_HEIGHT - ui_font_height(ui_font)) / 2, KIT_WIDTH - 26, i == *row, arg);
        }
        if (count > shown)
        {
            const int track = shown * UI_ROW_HEIGHT, length = track * shown / count > 8 ? track * shown / count : 8;
            ui_box(KIT_WIDTH - 6, UI_TOP, 2, track, ui_color.panel);
            ui_box(KIT_WIDTH - 6, UI_TOP + (track - length) * first / (count - shown), 2, length, ui_color.accent);
        }
        ui_present();

        const uint32_t keys = ui_keys(-1);
        if (count > 0 && (keys & KIT_UP))
            *row = (*row + count - 1) % count;
        else if (count > 0 && (keys & KIT_DOWN))
            *row = (*row + 1) % count;
        else if (keys & KIT_LEFT)
            *row -= shown;
        else if (keys & KIT_RIGHT)
            *row += shown;
        else
            return keys;
    }
}
