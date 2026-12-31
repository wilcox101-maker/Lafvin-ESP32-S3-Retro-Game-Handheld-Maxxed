// ZX Spectrum: the kit's side of the emulator in components/zx. It shares the MSX's app: app_main hands over to it.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Controls, ROM files and limits: docs/lafvin/zx.md
#include <rg_system.h>
#include <stdlib.h>
#include <string.h>

#include "frame_skip.h"
#include "zx.h"

#define AUDIO_SAMPLE_RATE (32000)
#define SAMPLES_MAX       (AUDIO_SAMPLE_RATE / 50 + 32)
#define BIOS_FOLDER       RG_BASE_PATH_BIOS "/zx"

static rg_app_t *app;
static rg_surface_t *updates[2], *currentUpdate;
static bool haveRom[2]; // 48K, 128K

static const char *SETTING_STICK = "Joystick";
static const char *SETTING_START = "StartKey";
static const char *SETTING_B = "BKey";
static const char *SETTING_MACHINE = "Machine";
static const char *SETTING_TAPE = "FastTape";

enum {MACHINE_AUTO, MACHINE_48K, MACHINE_128K, MACHINE_COUNT};
static int stick, startKey, bKey, machine, fastTape;

#ifdef ZXTEST
#include "zx_selftest.h"
#endif

// ---- Keyboard ----

#define WITH_CAPS   0x40 // Pressed together with Caps Shift: the keys that later Spectrums had of their own
#define WITH_SYMBOL 0x80
typedef struct
{
    char name[4];
    char symbol; // What Symbol Shift makes of it
    uint8_t key;
} kbd_key_t;
#define ROWS 5
#define COLS 10
static const kbd_key_t keyboard[ROWS][COLS] = {
    {{"1", '!', ZX_KEY(3, 0)}, {"2", '@', ZX_KEY(3, 1)}, {"3", '#', ZX_KEY(3, 2)}, {"4", '$', ZX_KEY(3, 3)}, {"5", '%', ZX_KEY(3, 4)},
     {"6", '&', ZX_KEY(4, 4)}, {"7", '\'', ZX_KEY(4, 3)}, {"8", '(', ZX_KEY(4, 2)}, {"9", ')', ZX_KEY(4, 1)}, {"0", '_', ZX_KEY(4, 0)}},
    {{"Q", 0, ZX_KEY(2, 0)}, {"W", 0, ZX_KEY(2, 1)}, {"E", 0, ZX_KEY(2, 2)}, {"R", '<', ZX_KEY(2, 3)}, {"T", '>', ZX_KEY(2, 4)},
     {"Y", '[', ZX_KEY(5, 4)}, {"U", ']', ZX_KEY(5, 3)}, {"I", 0, ZX_KEY(5, 2)}, {"O", ';', ZX_KEY(5, 1)}, {"P", '"', ZX_KEY(5, 0)}},
    {{"A", '~', ZX_KEY(1, 0)}, {"S", '|', ZX_KEY(1, 1)}, {"D", '\\', ZX_KEY(1, 2)}, {"F", '{', ZX_KEY(1, 3)}, {"G", '}', ZX_KEY(1, 4)},
     {"H", '^', ZX_KEY(6, 4)}, {"J", '-', ZX_KEY(6, 3)}, {"K", '+', ZX_KEY(6, 2)}, {"L", '=', ZX_KEY(6, 1)}, {"ENT", 0, ZX_KEY_ENTER}},
    {{"CAP", 0, ZX_KEY_SHIFT}, {"Z", ':', ZX_KEY(0, 1)}, {"X", '`', ZX_KEY(0, 2)}, {"C", '?', ZX_KEY(0, 3)}, {"V", '/', ZX_KEY(0, 4)},
     {"B", '*', ZX_KEY(7, 4)}, {"N", ',', ZX_KEY(7, 3)}, {"M", '.', ZX_KEY(7, 2)}, {"SYM", 0, ZX_KEY_SYMBOL}, {"SPC", 0, ZX_KEY_SPACE}},
    {{"DEL", 0, ZX_KEY(4, 0) | WITH_CAPS}, {"BRK", 0, ZX_KEY_SPACE | WITH_CAPS}, {"EDT", 0, ZX_KEY(3, 0) | WITH_CAPS},
     {"LCK", 0, ZX_KEY(3, 1) | WITH_CAPS}, {"EXT", 0, ZX_KEY_SHIFT | WITH_SYMBOL}, {"GRA", 0, ZX_KEY(4, 1) | WITH_CAPS},
     {"<", 0, ZX_KEY(3, 4) | WITH_CAPS}, {"v", 0, ZX_KEY(4, 4) | WITH_CAPS}, {"^", 0, ZX_KEY(4, 3) | WITH_CAPS}, {">", 0, ZX_KEY(4, 2) | WITH_CAPS}},
};
static bool keyboardOpen;
static int keyboardRow = 2, keyboardCol = 9;
static bool capsHeld, symbolHeld; // Stay down until the next key

static void press(int key)
{
    zx_key(key & 0x3F, true);
    if (key & WITH_CAPS)
        zx_key(ZX_KEY_SHIFT, true);
    if (key & WITH_SYMBOL)
        zx_key(ZX_KEY_SYMBOL, true);
}

static void draw_letter(uint8_t *out, char c, int colour)
{
    const uint8_t *shape = zx_font() + (c - ' ') * 8;
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
            if (shape[y] & (0x80 >> x))
                out[y * ZX_WIDTH + x] = colour;
}

static void keyboard_draw(uint8_t *pixels)
{
    const int cell_w = 28, cell_h = 13, left = (ZX_WIDTH - COLS * cell_w) / 2, top = ZX_HEIGHT - 6 - ROWS * cell_h;
    enum {BLACK = 0, BLUE = 1, RED = 2, GREY = 7, CYAN = 13, YELLOW = 14, WHITE = 15};
    for (int y = -2; y < ROWS * cell_h + 1; y++)
        memset(pixels + (top + y) * ZX_WIDTH + left - 2, BLACK, COLS * cell_w + 3);
    for (int row = 0; row < ROWS; row++)
    {
        for (int col = 0; col < COLS; col++)
        {
            const kbd_key_t *k = &keyboard[row][col];
            bool here = row == keyboardRow && col == keyboardCol;
            bool held = (k->key == ZX_KEY_SHIFT && capsHeld) || (k->key == ZX_KEY_SYMBOL && symbolHeld);
            int back = here ? WHITE : held ? YELLOW : BLUE, length = strlen(k->name) + (k->symbol != 0);
            uint8_t *cell = pixels + (top + row * cell_h) * ZX_WIDTH + left + col * cell_w;
            for (int y = 0; y < cell_h - 1; y++)
                memset(cell + y * ZX_WIDTH, back, cell_w - 1);
            cell += 2 * ZX_WIDTH + (cell_w - 1 - length * 8) / 2;
            for (const char *c = k->name; *c; c++, cell += 8)
                draw_letter(cell, *c, here || held ? BLACK : WHITE);
            if (k->symbol)
                draw_letter(cell, k->symbol, here ? RED : CYAN);
        }
    }
}

// The keyboard takes the buttons: arrows move, A presses for as long as it is held, B closes
static void keyboard_input(uint32_t joystick)
{
    static int64_t next;
    static uint32_t before;
    static bool used;
    uint32_t pressed = joystick & ~before, arrows = RG_KEY_UP | RG_KEY_DOWN | RG_KEY_LEFT | RG_KEY_RIGHT;
    before = joystick;
    if ((joystick & arrows) && ((pressed & arrows) || rg_system_timer() > next))
    {
        keyboardCol += (joystick & RG_KEY_RIGHT) ? 1 : (joystick & RG_KEY_LEFT) ? COLS - 1 : 0;
        keyboardRow += (joystick & RG_KEY_DOWN) ? 1 : (joystick & RG_KEY_UP) ? ROWS - 1 : 0;
        keyboardCol %= COLS, keyboardRow %= ROWS;
        next = rg_system_timer() + ((pressed & arrows) ? 350000 : 100000);
    }
    int key = keyboard[keyboardRow][keyboardCol].key;
    if (key == ZX_KEY_SHIFT || key == ZX_KEY_SYMBOL)
    {
        bool *held = key == ZX_KEY_SHIFT ? &capsHeld : &symbolHeld;
        if (pressed & RG_KEY_A)
            *held = !*held;
    }
    else if (joystick & RG_KEY_A)
        press(key), used = true;
    else if (used)
        used = capsHeld = symbolHeld = false;
    if (capsHeld)
        zx_key(ZX_KEY_SHIFT, true);
    if (symbolHeld)
        zx_key(ZX_KEY_SYMBOL, true);
    if (pressed & RG_KEY_B)
        keyboardOpen = capsHeld = symbolHeld = false;
}

// What the arrows and A stand for: up, down, left, right, fire. Kempston is a port of its own, the others were wired to keys
static const struct {const char *name; char keys[6];} sticks[] = {
    {"Kempston", ""}, {"Sinclair 1", "98670"}, {"Sinclair 2", "43125"}, {"Cursor", "76580"},
    {"QAOP Space", "QAOP "}, {"QAOP M", "QAOPM"}, {"QZ IP Space", "QZIP "},
};

// What the START and B buttons can press
static const struct {const char *name; int8_t key;} choices[] = {
    {"Enter", ZX_KEY_ENTER}, {"Space", ZX_KEY_SPACE}, {"0", ZX_KEY(4, 0)}, {"1", ZX_KEY(3, 0)}, {"2", ZX_KEY(3, 1)}, {"3", ZX_KEY(3, 2)},
    {"4", ZX_KEY(3, 3)}, {"5", ZX_KEY(3, 4)}, {"S", ZX_KEY(1, 1)}, {"Q", ZX_KEY(2, 0)}, {"P", ZX_KEY(5, 0)}, {"M", ZX_KEY(7, 2)}, {"N", ZX_KEY(7, 3)},
    {"H", ZX_KEY(6, 4)}, {"Caps Shift", ZX_KEY_SHIFT}, {"Symbol Shift", ZX_KEY_SYMBOL}, {"Up (jump)", -1},
};

static void game_input(uint32_t joystick)
{
    static const struct {uint32_t button; uint8_t bit;} map[] = {
        {RG_KEY_UP, ZX_JOY_UP}, {RG_KEY_DOWN, ZX_JOY_DOWN}, {RG_KEY_LEFT, ZX_JOY_LEFT}, {RG_KEY_RIGHT, ZX_JOY_RIGHT}, {RG_KEY_A, ZX_JOY_FIRE},
    };
    int kempston = 0;
    if ((joystick & RG_KEY_B) && choices[bKey].key < 0)
        joystick |= RG_KEY_UP;
    else if (joystick & RG_KEY_B)
        press(choices[bKey].key);
    if ((joystick & RG_KEY_START) && choices[startKey].key < 0)
        joystick |= RG_KEY_UP;
    else if (joystick & RG_KEY_START)
        press(choices[startKey].key);
    for (size_t i = 0; i < RG_COUNT(map); i++)
    {
        if (!(joystick & map[i].button))
            continue;
        if (stick == 0)
            kempston |= map[i].bit;
        else
            press(zx_key_of(sticks[stick].keys[i]));
    }
    zx_joystick(kempston);
}

// ---- Files ----

static bool load_rom(const char *name, int model, int which, int parts)
{
    void *data;
    size_t size;
    char path[RG_PATH_MAX + 1];
    snprintf(path, sizeof(path), "%s/%s", BIOS_FOLDER, name);
    if (!rg_storage_exists(path) || !rg_storage_read_file(path, &data, &size, 0))
        return false;
    bool ok = size == parts * ZX_ROM_SIZE;
    for (int i = 0; ok && i < parts; i++)
        zx_set_rom(model, which + i, (uint8_t *)data + i * ZX_ROM_SIZE);
    if (!ok)
        RG_LOGE("%s is %d bytes, not %d", path, (int)size, parts * ZX_ROM_SIZE);
    free(data);
    return ok;
}

static bool load_roms(void)
{
    haveRom[ZX_48K] = load_rom("48.rom", ZX_48K, 0, 1);
    haveRom[ZX_128K] = load_rom("128.rom", ZX_128K, 0, 2) ||
                       (load_rom("128-0.rom", ZX_128K, 0, 1) && load_rom("128-1.rom", ZX_128K, 1, 1));
    if (!haveRom[ZX_48K] && haveRom[ZX_128K]) // The 128K's second half is the 48K's, but for a few bytes
        haveRom[ZX_48K] = load_rom("128-1.rom", ZX_48K, 0, 1);
    return haveRom[ZX_48K] || haveRom[ZX_128K];
}

// Starts what the path names: from the beginning, on the right machine
static bool start_game(const char *path)
{
    void *data;
    size_t size;
    if (!rg_storage_read_file(path, &data, &size, 0))
        return rg_gui_alert(_("Error"), "Cannot read this file."), false;
    zx_file_t type = zx_file_type(data, size, rg_extension(path));
    bool ok = false;
    if (type == ZX_FILE_TAP || type == ZX_FILE_TZX)
    {
        int model = machine == MACHINE_AUTO ? (strstr(rg_basename(path), "128") ? ZX_128K : ZX_48K) : machine == MACHINE_128K ? ZX_128K : ZX_48K;
        if (!haveRom[model])
            model = !model;
        ok = zx_tape_insert(type, data, size); // Keeps the data
        if (!ok)
            free(data);
        zx_reset(model);
        zx_autoload();
    }
    else
    {
        int model = zx_snapshot_model(type, data, size);
        if (model >= 0 && !haveRom[model])
            rg_gui_alert(_("BIOS file missing!"), model ? "This game needs 128.rom in\nretro-go/bios/zx on the card." : "This game needs 48.rom in\nretro-go/bios/zx on the card.");
        else
            ok = zx_snapshot_load(type, data, size);
        free(data);
    }
    RG_LOGI("%s: %d bytes, type %d, %s", path, (int)size, type, zx_model() ? "128K" : "48K");
    if (!ok)
        rg_gui_alert(_("Error"), "This file is damaged or for\nanother machine.");
    return ok;
}

// ---- What the menus call ----

static bool save_state_handler(const char *filename)
{
    size_t size = zx_state_size();
    uint8_t *data = rg_alloc(size, MEM_SLOW);
    zx_state_save(data);
    bool ok = rg_storage_write_file(filename, data, size, 0);
    free(data);
    return ok;
}

static bool load_state_handler(const char *filename)
{
    void *data;
    size_t size;
    if (!rg_storage_read_file(filename, &data, &size, 0))
        return false;
    bool ok = zx_state_load(data, size);
    free(data);
    if (!ok)
        rg_gui_alert(_("Load failed"), "This save comes from another\nversion of the emulator, or its\nROM file is missing.");
    return ok;
}

static bool reset_handler(bool hard) { return start_game(app->romPath); }

static bool screenshot_handler(const char *filename, int width, int height)
{
    return rg_surface_save_image_file(currentUpdate, filename, width, height);
}

static void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW)
        rg_display_submit(currentUpdate, 0);
}

static int step(int value, int count, rg_gui_event_t event)
{
    return event == RG_DIALOG_PREV ? (value + count - 1) % count : event == RG_DIALOG_NEXT ? (value + 1) % count : value;
}

static rg_gui_event_t stick_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int next = step(stick, RG_COUNT(sticks), event);
    if (next != stick)
        rg_settings_set_number(NS_FILE, SETTING_STICK, stick = next);
    strcpy(option->value, sticks[stick].name);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t button_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int *which = option->arg ? &startKey : &bKey;
    int next = step(*which, RG_COUNT(choices), event);
    if (next != *which)
        rg_settings_set_number(NS_FILE, option->arg ? SETTING_START : SETTING_B, *which = next);
    strcpy(option->value, choices[*which].name);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t machine_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    static const char *names[] = {"Auto", "48K", "128K"};
    int next = step(machine, MACHINE_COUNT, event);
    if (next != machine)
        rg_settings_set_number(NS_FILE, SETTING_MACHINE, machine = next);
    strcpy(option->value, names[machine]);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t fast_tape_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int next = step(fastTape, 2, event);
    if (next != fastTape)
        rg_settings_set_number(NS_FILE, SETTING_TAPE, fastTape = next);
    zx_set_tape_sound(!fastTape);
    strcpy(option->value, fastTape ? _("On") : _("Off"));
    return RG_DIALOG_VOID;
}

static rg_gui_event_t rewind_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event != RG_DIALOG_ENTER)
        return RG_DIALOG_VOID;
    zx_tape_rewind();
    rg_gui_alert("Rewind tape", "The tape is at its start.");
    return RG_DIALOG_REDRAW;
}

static bool is_tape(const char *path) { return rg_extension_match(path, "tap tzx"); }

// The game goes on and finds the other tape in the player
static rg_gui_event_t change_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event != RG_DIALOG_ENTER)
        return RG_DIALOG_VOID;
    char *path = rg_gui_file_picker("Change tape", rg_dirname(app->romPath), &is_tape, false, false);
    void *data;
    size_t size;
    if (path && rg_storage_read_file(path, &data, &size, 0))
    {
        if (!zx_tape_insert(zx_file_type(data, size, rg_extension(path)), data, size))
            free(data), rg_gui_alert("Change tape", "Cannot open this file.");
    }
    free(path);
    return RG_DIALOG_REDRAW;
}

static void options_handler(rg_gui_option_t *dest)
{
    *dest++ = (rg_gui_option_t){0, "Joystick", "-", RG_DIALOG_FLAG_NORMAL, &stick_cb};
    *dest++ = (rg_gui_option_t){1, "START presses", "-", RG_DIALOG_FLAG_NORMAL, &button_cb};
    *dest++ = (rg_gui_option_t){0, "B presses", "-", RG_DIALOG_FLAG_NORMAL, &button_cb};
    *dest++ = (rg_gui_option_t){0, _("Frame skip"), "-", RG_DIALOG_FLAG_NORMAL, &frame_skip_update_cb};
    if (zx_tape_inserted())
    {
        *dest++ = (rg_gui_option_t){0, "Fast tape", "-", RG_DIALOG_FLAG_NORMAL, &fast_tape_cb};
        *dest++ = (rg_gui_option_t){0, "Rewind tape", NULL, RG_DIALOG_FLAG_NORMAL, &rewind_cb};
        *dest++ = (rg_gui_option_t){0, "Change tape", NULL, RG_DIALOG_FLAG_NORMAL, &change_cb};
        *dest++ = (rg_gui_option_t){0, "Machine", "-", RG_DIALOG_FLAG_NORMAL, &machine_cb}; // From the next reset on
    }
    *dest++ = (rg_gui_option_t)RG_DIALOG_END;
}

void zx_main(void)
{
    const rg_handlers_t handlers = {
        .loadState = &load_state_handler,
        .saveState = &save_state_handler,
        .reset = &reset_handler,
        .screenshot = &screenshot_handler,
        .event = &event_handler,
        .options = &options_handler,
    };

    app = rg_system_reinit(AUDIO_SAMPLE_RATE, &handlers, NULL);

    for (int i = 0; i < 2; i++)
    {
        updates[i] = rg_surface_create(ZX_WIDTH, ZX_HEIGHT, RG_PIXEL_PAL565_BE, MEM_SLOW);
        for (int c = 0; c < 256; c++)
        {
            const uint8_t *rgb = zx_colours[c & 15];
            uint16_t v = (rgb[0] >> 3) << 11 | (rgb[1] >> 2) << 5 | rgb[2] >> 3;
            updates[i]->palette[c] = v << 8 | v >> 8;
        }
    }
    currentUpdate = updates[0];

    stick = (unsigned)rg_settings_get_number(NS_FILE, SETTING_STICK, 0) % RG_COUNT(sticks);
    startKey = (unsigned)rg_settings_get_number(NS_FILE, SETTING_START, 0) % RG_COUNT(choices);
    bKey = (unsigned)rg_settings_get_number(NS_FILE, SETTING_B, 1) % RG_COUNT(choices);
    machine = (unsigned)rg_settings_get_number(NS_FILE, SETTING_MACHINE, 0) % MACHINE_COUNT;
    fastTape = rg_settings_get_number(NS_FILE, SETTING_TAPE, 1) != 0;

    if (!zx_init(AUDIO_SAMPLE_RATE))
        RG_PANIC("Not enough memory for the Spectrum");
    if (!load_roms())
    {
        rg_gui_alert(_("BIOS file missing!"), "Spectrum games need 48.rom, and\n128.rom for the 128K, in\nretro-go/bios/zx on the card.");
        rg_system_exit();
    }
    zx_set_tape_sound(!fastTape);
    if (!start_game(app->romPath))
        rg_system_exit();

    if (app->bootFlags & RG_BOOT_RESUME)
        rg_emu_load_state(app->saveSlot);

    rg_system_set_tick_rate(50);
    frame_skip_init();

    int skipFrames = 0, hurried = 0, silence = 0;
    bool selectBefore = false;

    while (true)
    {
        const int64_t startTime = rg_system_timer();
        uint32_t joystick = rg_input_read_gamepad();
        bool slowFrame = false;
#ifdef ZXTEST
        joystick = selftest_buttons();
#endif

        if (joystick & (RG_KEY_MENU | RG_KEY_OPTION))
        {
            frame_skip_show();
            if (joystick & RG_KEY_MENU)
                rg_gui_game_menu();
            else
                rg_gui_options_menu();
            continue;
        }

        if (!zx_autoload_busy())
            zx_keys_release();
        zx_joystick(0);
        bool select = joystick & RG_KEY_SELECT;
        if (select && !selectBefore)
            keyboardOpen = !keyboardOpen, capsHeld = symbolHeld = false;
        selectBefore = select;
        if (keyboardOpen)
            keyboard_input(joystick);
        else
            game_input(joystick);

        // While a tape loads: as fast as it goes, without sound and with one picture in ten
        bool hurry = fastTape && (zx_tape_playing() || zx_autoload_busy());
        bool drawFrame = hurry ? ++hurried % 10 == 0 : !skipFrames;
#ifdef ZXTEST
        drawFrame = selftest_draws();
#endif

        zx_run_frame(drawFrame ? currentUpdate->data : NULL);

        if (drawFrame)
        {
            if (keyboardOpen)
                keyboard_draw(currentUpdate->data);
            slowFrame = !rg_display_sync(false);
            rg_display_submit(currentUpdate, 0);
            currentUpdate = updates[currentUpdate == updates[0]];
        }

        static int16_t mono[SAMPLES_MAX]; // Not on the stack: it is small
        static rg_audio_sample_t stereo[SAMPLES_MAX];
        int count = zx_audio(mono, SAMPLES_MAX);
        for (int i = 0; i < count; i++)
            stereo[i].left = stereo[i].right = mono[i];

        const char *problem = zx_tape_problem();
        if (problem)
        {
            char text[80];
            snprintf(text, sizeof(text), "This tape has a part of a kind\n(%s) that is not supported.", problem);
            rg_gui_alert("Tape", text);
        }

        int work = rg_system_timer() - startTime;
        rg_system_tick(work);
#ifdef ZXTEST
        selftest_frame(updates[currentUpdate == updates[0]], drawFrame, work);
#endif
        // Without new samples the sound hardware repeats its last ones: leave it with silence
        silence = hurry ? silence + 1 : 0;
        if (hurry)
        {
            skipFrames = 0;
            if (silence > 3)
            {
                if (drawFrame)
                    rg_task_delay(1); // Nothing else here waits: let the system's own tasks run
                continue;
            }
            memset(stereo, 0, count * sizeof(*stereo));
        }
        rg_audio_submit(stereo, count); // The sound sets the pace
        skipFrames = frame_skip_next(skipFrames, work, 1000000 / 50, drawFrame, slowFrame);
    }
}
