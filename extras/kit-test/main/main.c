// Kit test: tries the buttons, screen, sound and light, and tells about the card, memory, chip, flash and Wi-Fi around.
// The first extra app, and the example to start another one from. MIT licence, see extras/LICENCE.txt.
#include "facts.h"

#include <kit.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_rom_sys.h>
#endif

#define RATE 32000
#define FRAME (RATE / 60)
#define BLACK KIT_RGB(0, 0, 0)
#define WHITE KIT_RGB(255, 255, 255)
#define GREY  KIT_RGB(70, 70, 80)
#define SOFT  KIT_RGB(150, 150, 165)
#define GREEN KIT_RGB(40, 200, 90)
#define COUNT(list) ((int)(sizeof(list) / sizeof(list[0])))

#ifdef KIT_CRASH // for store_qemu.sh: an app that never gets as far as its start
__attribute__((constructor)) static void crash(void)
{
    esp_rom_printf("test: crashing before the start\n");
    abort();
}
#endif

static uint16_t *screen;
static bool sound;
static lines_t lines;
static int line_count;

static void text(int x, int y, uint16_t color, const char *what)
{
    kit_text(screen, x, y, 1, color, what);
}

static void begin(const char *title, const char *help)
{
    kit_fill(screen, 0, 0, KIT_WIDTH, KIT_HEIGHT, BLACK);
    kit_text(screen, 8, 6, 2, WHITE, title);
    text(4, 228, SOFT, help);
}

static void show(void)
{
    kit_show(screen, KIT_WIDTH, 0, 0, KIT_WIDTH, KIT_HEIGHT);
}

// ---- Buttons: where they are on the board, seen from the front -----------------------------------------------------

static const struct {const char *name; uint32_t button; int x, y, size;} buttons[] = { // x and y: the middle
    {"UP", KIT_UP, 80, 62, 13}, {"DOWN", KIT_DOWN, 80, 146, 13}, {"LEFT", KIT_LEFT, 36, 104, 13}, {"RIGHT", KIT_RIGHT, 124, 104, 13},
    {"A", KIT_A, 236, 134, 13}, {"B", KIT_B, 288, 84, 13}, {"START", KIT_START, 194, 154, 7}, {"SELECT", KIT_SELECT, 154, 154, 7},
    {"MENU", KIT_MENU, 154, 48, 7}, {"OPTION", KIT_OPTION, 194, 48, 7}, // in the order of the bits in kit.h
};

static void disc(int x, int y, int radius, uint16_t color)
{
    for (int row = -radius; row <= radius; row++)
    {
        const int half = (int)sqrtf(radius * radius + radius - row * row);
        kit_fill(screen, x - half, y + row, half * 2 + 1, 1, color);
    }
}

static void draw_buttons(uint32_t held)
{
    char line[64];
    begin("BUTTONS", "Hold MENU for a second: back");
    for (int i = 0; i < COUNT(buttons); i++)
    {
        const bool now = held & buttons[i].button;
        const uint16_t color = now ? WHITE : button_times[i].presses ? GREEN : GREY;
        const int size = buttons[i].size, x = buttons[i].x, y = buttons[i].y;
        if (size > 10)
            disc(x, y, size, color);
        else
            kit_fill(screen, x - size, y - size, size * 2, size * 2, color);
        text(x - (int)strlen(buttons[i].name) * 3, y + size + 3, WHITE, buttons[i].name);
    }
    text(8, 180, SOFT, "Last press in ms, and contact bounces so far");
    for (int i = 0; i < COUNT(buttons); i++)
    {
        snprintf(line, sizeof(line), "%-6s %4d %2d", buttons[i].name, (int)(button_times[i].held_ms % 10000), (int)(button_times[i].bounces % 100));
        text(8 + i / 4 * 106, 191 + i % 4 * 9, button_times[i].presses ? GREEN : SOFT, line);
    }
    show();
}

// ---- Screen --------------------------------------------------------------------------------------------------------

#define PATTERNS 10
static void draw_pattern(int number)
{
    static const uint16_t plain[] = {KIT_RGB(255, 0, 0), KIT_RGB(0, 255, 0), KIT_RGB(0, 0, 255), WHITE, BLACK};
    if (number > 0 && number <= COUNT(plain))
        kit_fill(screen, 0, 0, KIT_WIDTH, KIT_HEIGHT, plain[number - 1]);
    else if (number == 0) // every step of each colour, and of grey
    {
        begin("SCREEN", "LEFT RIGHT: next picture   B: back");
        for (int i = 0; i < 64; i++)
        {
            const int x = i * 5, five = i / 2 << 3, six = i << 2;
            kit_fill(screen, x, 30, 5, 44, KIT_RGB(five, 0, 0));
            kit_fill(screen, x, 76, 5, 44, KIT_RGB(0, six, 0));
            kit_fill(screen, x, 122, 5, 44, KIT_RGB(0, 0, five));
            kit_fill(screen, x, 168, 5, 44, KIT_RGB(five, six, five));
        }
    }
    else if (number == 6) // colour bars
        for (int i = 0; i < 8; i++)
            kit_fill(screen, i * 40, 0, 40, KIT_HEIGHT, KIT_RGB(i & 2 ? 0 : 255, i & 4 ? 0 : 255, i & 1 ? 0 : 255));
    else if (number == 7) // lines every 20 dots and the outermost dots: is any side cut off?
    {
        kit_fill(screen, 0, 0, KIT_WIDTH, KIT_HEIGHT, WHITE);
        kit_fill(screen, 1, 1, KIT_WIDTH - 2, KIT_HEIGHT - 2, BLACK);
        for (int x = 20; x < KIT_WIDTH; x += 20)
            kit_fill(screen, x, 0, 1, KIT_HEIGHT, GREY);
        for (int y = 20; y < KIT_HEIGHT; y += 20)
            kit_fill(screen, 0, y, KIT_WIDTH, 1, GREY);
    }
    else // single dots, then single lines: do they stay sharp and still?
        for (int i = 0; i < KIT_WIDTH * KIT_HEIGHT; i++)
            screen[i] = (number == 8 ? i % KIT_WIDTH + i / KIT_WIDTH : i % KIT_WIDTH) & 1 ? WHITE : BLACK;
    show();
}

// ---- Sound: one 60th of a second each time, and the sound's buffer paces the whole app -------------------------------

static int volume = 50, tone = 3, side = 1, sweep;
static const int tones[] = {100, 200, 300, 440, 600, 1000, 2000, 4000, 8000};
static const char *const sides[] = {"left, then right", "both", "left", "right"};

static void play(bool on)
{
    static int16_t samples[FRAME * 2];
    static float phase;
    static int time;
    const float pitch = sweep ? 100 * powf(80, 1 - sweep / 480.0f) : tones[tone]; // 100 Hz to 8 kHz in 8 seconds
    if (!sound)
    {
        wait_frame();
        return;
    }
    for (int i = 0; i < FRAME; i++, time++)
    {
        const int16_t value = on || sweep ? (int16_t)(sinf(phase) * 12000) : 0;
        const bool right_now = time / RATE & 1;
        samples[i * 2] = side == 3 || (side == 0 && right_now && !sweep) ? 0 : value;
        samples[i * 2 + 1] = side == 2 || (side == 0 && !right_now && !sweep) ? 0 : value;
        phase += 2 * (float)M_PI * pitch / RATE;
        if (phase > 2 * (float)M_PI)
            phase -= 2 * (float)M_PI;
    }
    if (sweep)
        sweep--;
    kit_sound(samples, FRAME, volume);
    wait_frame();
}

static void draw_sound(void)
{
    char line[64];
    begin("SOUND", "B: back");
    snprintf(line, sizeof(line), "Tone      %d Hz", tones[tone]);
    text(8, 40, WHITE, line);
    snprintf(line, sizeof(line), "Loudness  %d %%", volume);
    text(8, 56, WHITE, line);
    snprintf(line, sizeof(line), "Side      %s", sides[side]);
    text(8, 72, WHITE, line);
    if (!sound)
        text(8, 96, WHITE, "The sound did not start");
    text(8, 120, SOFT, "Hold A       play the tone");
    text(8, 134, SOFT, "LEFT RIGHT   lower or higher");
    text(8, 148, SOFT, "UP DOWN      louder or quieter");
    text(8, 162, SOFT, "SELECT       side. The kit has one speaker,");
    text(8, 174, SOFT, "             so one side may be silent");
    text(8, 188, SOFT, "START        slide from 100 Hz to 8 kHz");
    show();
}

// ---- Light --------------------------------------------------------------------------------------------------------

static const struct {const char *name; uint8_t red, green, blue;} lights[] = {
    {"Red", 40, 0, 0}, {"Green", 0, 40, 0}, {"Blue", 0, 0, 40}, {"Yellow", 30, 30, 0}, {"Cyan", 0, 30, 30},
    {"Magenta", 30, 0, 30}, {"White", 25, 25, 25}, {"Off", 0, 0, 0},
};

static void draw_light(int number)
{
    begin("LIGHT", "LEFT RIGHT: next colour   B: back");
    disc(160, 110, 40, KIT_RGB(lights[number].red * 6, lights[number].green * 6, lights[number].blue * 6));
    kit_text(screen, 160 - (int)strlen(lights[number].name) * 6, 166, 2, WHITE, lights[number].name);
    text(8, 200, SOFT, "The RGB light of the board that carries the chip");
    show();
    led_set(lights[number].red, lights[number].green, lights[number].blue);
}

// ---- Pages of lines ---------------------------------------------------------------------------------------------------

typedef int (*facts_t)(lines_t out);
static const struct {const char *name, *about, *help, *busy; facts_t facts, more;} pages[] = {
    {"BUTTONS", "Their places, press times and bounces", NULL, NULL, NULL, NULL},
    {"SCREEN",  "Colours, edges and single dots", NULL, NULL, NULL, NULL},
    {"SOUND",   "Tones and a slide", NULL, NULL, NULL, NULL},
    {"LIGHT",   "The board's RGB light", NULL, NULL, NULL, NULL},
    {"CARD",    "Type, size, space and speed", "A: reading speed   B: back", "Reading, a few seconds...", facts_card, facts_card_speed},
    {"MEMORY",  "Free, lowest and largest piece", "A: reading speed   B: back", "Reading...", facts_memory, facts_memory_speed},
    {"CHIP",    "Model, clock, flash and warmth", "B: back", NULL, facts_chip, NULL},
    {"FLASH",   "What is where in the 16 MB", "B: back", NULL, facts_flash, NULL},
    {"WI-FI",   "Networks around, only listening", "A: again   B: back", "Listening, a few seconds...", facts_wifi, NULL},
};
enum {BUTTONS, SCREEN, SOUND, LIGHT, CARD, MEMORY, CHIP, FLASH, WIFI, PAGES};
_Static_assert(COUNT(pages) == PAGES, "a page without a name");

static void draw_lines(int page, const char *busy)
{
    begin(pages[page].name, pages[page].help);
    for (int i = 0; i < line_count; i++)
        text(4, 28 + i * 12, WHITE, lines[i]);
    if (busy)
        text(4, 28 + line_count * 12 + 4, GREEN, busy);
    show();
}

static void read_lines(int page, bool more)
{
    lines_t extra;
    line_count = 0;
    if (page == WIFI)
        draw_lines(page, pages[page].busy);
    else if (page == CARD)
        draw_lines(page, "Reading...");
    line_count = pages[page].facts(lines);
    if (more && pages[page].more)
    {
        draw_lines(page, pages[page].busy);
        const int count = pages[page].more(extra);
        for (int i = 0; i < count && line_count < LINES; i++)
            memcpy(lines[line_count++], extra[i], sizeof(extra[0]));
    }
    draw_lines(page, NULL);
}

static void draw_menu(int cursor)
{
    begin("KIT TEST", "UP DOWN A: open   B or RESET: to the launcher");
    for (int i = 0; i < PAGES; i++)
    {
        const int y = 34 + i * 21;
        if (i == cursor)
            kit_fill(screen, 4, y - 4, KIT_WIDTH - 8, 18, GREEN);
        text(12, y, i == cursor ? BLACK : WHITE, pages[i].name);
        text(80, y, i == cursor ? BLACK : SOFT, pages[i].about);
    }
    show();
}

void kit_main(void)
{
    int page = -1, cursor = 0, pattern = 0, light = 0, menu_held = 0, second = 0;
    uint32_t before = ~0u; // a button still held from the launcher doesn't count

#ifdef ESP_PLATFORM
    ESP_LOGI("test", "file '%s', card %s", kit_file(), kit_card_ready() ? "ready" : "missing");
#ifdef KIT_QEMU // nobody can press a button there: read every page once
    if (strcmp(kit_file(), "crash") == 0)
        abort();
    for (int i = CARD; i < PAGES; i++)
    {
        for (int more = 0; more < 2; more++)
        {
            const facts_t facts = more ? pages[i].more : pages[i].facts;
            const int count = facts ? facts(lines) : 0;
            for (int j = 0; j < count; j++)
                esp_rom_printf("PAGE %s: %s\n", pages[i].name, lines[j]);
        }
    }
    return;
#endif
    screen = heap_caps_malloc(KIT_WIDTH * KIT_HEIGHT * 2, MALLOC_CAP_SPIRAM);
#else
    screen = malloc(KIT_WIDTH * KIT_HEIGHT * 2);
#endif
    if (!screen)
        return;
    sound = kit_sound_start(RATE);
    draw_menu(cursor);

    while (true)
    {
        const uint32_t held = kit_buttons(), pressed = held & ~before;
        const int step = (pressed & KIT_RIGHT ? 1 : 0) - (pressed & KIT_LEFT ? 1 : 0);
        const bool changed = held != before;
        before = held;
        menu_held = held & KIT_MENU ? menu_held + 1 : 0;

        if (page < 0)
        {
            const int move = (pressed & KIT_DOWN ? 1 : 0) - (pressed & KIT_UP ? 1 : 0);
            if (pressed & KIT_B || menu_held == 60)
                break;
            if (move)
                draw_menu(cursor = (cursor + move + PAGES) % PAGES);
            if (pressed & (KIT_A | KIT_START))
            {
                page = cursor;
                if (page == BUTTONS)
                    buttons_watch(true), draw_buttons(0);
                else if (page == SCREEN)
                    draw_pattern(pattern = 0);
                else if (page == SOUND)
                    draw_sound();
                else if (page == LIGHT)
                    draw_light(light = 0);
                else
                    read_lines(page, false);
            }
            play(false);
            continue;
        }

        if (menu_held == 60 || (page != BUTTONS && pressed & KIT_B))
        {
            buttons_watch(false);
            if (page == LIGHT)
                led_set(0, 0, 0);
            page = -1;
            sweep = 0;
            menu_held = 61; // still held: that must not leave the app as well
            draw_menu(cursor);
        }
        else if (page == BUTTONS)
        {
            if (changed || ++second % 15 == 0) // the times are ready a little after the button
                draw_buttons(held);
        }
        else if (page == SCREEN && step)
            draw_pattern(pattern = (pattern + step + PATTERNS) % PATTERNS);
        else if (page == LIGHT && step)
            draw_light(light = (light + step + COUNT(lights)) % COUNT(lights));
        else if (page == SOUND && pressed)
        {
            const int louder = (pressed & KIT_UP ? 10 : 0) - (pressed & KIT_DOWN ? 10 : 0);
            tone = tone + step < 0 ? 0 : tone + step >= COUNT(tones) ? COUNT(tones) - 1 : tone + step;
            volume = volume + louder < 10 ? 10 : volume + louder > 100 ? 100 : volume + louder;
            if (pressed & KIT_SELECT)
                side = (side + 1) % COUNT(sides);
            if (pressed & KIT_START)
                sweep = sweep ? 0 : 480;
            draw_sound();
        }
        else if (page >= CARD && pressed & KIT_A && pages[page].busy)
            read_lines(page, true);
        else if ((page == CHIP || page == MEMORY) && ++second % 60 == 0 && line_count < 7 + 2 * (page == CHIP))
            read_lines(page, false); // once a second, but not over a speed that was measured

        play(page == SOUND && held & KIT_A);
    }
    led_set(0, 0, 0);
}
