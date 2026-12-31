// VIC-20: the kit's side of the emulator in components/vic20. It shares the MSX's app: app_main hands over to it.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Controls, ROM files and limits: docs/lafvin/vic20.md
#include <rg_system.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "frame_skip.h"
#include "vic20.h"

#define AUDIO_SAMPLE_RATE (32000)
#define SAMPLES_MAX       (AUDIO_SAMPLE_RATE / 50 + 32)
#define BIOS_FOLDER       RG_BASE_PATH_BIOS "/vic20"

static rg_app_t *app;
static rg_surface_t *updates[2], *currentUpdate;

static const char *SETTING_START = "StartKey";
static const char *SETTING_B = "BKey";
static const char *SETTING_STICK = "Joystick";
static const char *SETTING_MEMORY = "Memory";
static const char *SETTING_TAPE = "FastTape";
static const char *SETTING_SHAPE = "Stretched";

static const struct {const char *name; int8_t ram;} memories[] = {
    {"Auto", -1}, {"None", 0}, {"3 KB", VIC_RAM_3K}, {"8 KB", VIC_RAM_8K}, {"16 KB", VIC_RAM_16K}, {"24 KB", VIC_RAM_24K},
    {"All", VIC_RAM_24K | VIC_RAM_3K},
};
static int startKey, bKey, stickKeys, memory, fastTape;

#ifdef VICTEST
#include "vic20_selftest.h"
#endif

// ---- Keyboard ----

#define WITH_SHIFT 0x80
#define K(name, column, row) {name, VIC_KEY(column, row)}
typedef struct {char name[3]; uint8_t key;} kbd_key_t; // In the names: "_" is the left arrow, "^" the up arrow, "\" the pound
#define ROWS 6
#define COLS 11
static const kbd_key_t keyboard[ROWS][COLS] = {
    {K("_", 1, 0), K("1", 0, 0), K("2", 7, 0), K("3", 0, 1), K("4", 7, 1), K("5", 0, 2), K("6", 7, 2), K("7", 0, 3), K("8", 7, 3), K("9", 0, 4), K("0", 7, 4)},
    {K("Q", 6, 0), K("W", 1, 1), K("E", 6, 1), K("R", 1, 2), K("T", 6, 2), K("Y", 1, 3), K("U", 6, 3), K("I", 1, 4), K("O", 6, 4), K("P", 1, 5), K("@", 6, 5)},
    {K("A", 2, 1), K("S", 5, 1), K("D", 2, 2), K("F", 5, 2), K("G", 2, 3), K("H", 5, 3), K("J", 2, 4), K("K", 5, 4), K("L", 2, 5), K(":", 5, 5), K(";", 2, 6)},
    {K("Z", 4, 1), K("X", 3, 2), K("C", 4, 2), K("V", 3, 3), K("B", 4, 3), K("N", 3, 4), K("M", 4, 4), K(",", 3, 5), K(".", 4, 5), K("/", 3, 6), K("=", 5, 6)},
    {{"SH", VIC_KEY_SHIFT}, {"CT", VIC_KEY_CTRL}, {"C=", VIC_KEY_CBM}, {"ST", VIC_KEY_STOP}, {"RS", VIC_KEY_RESTORE}, K("+", 0, 5), K("-", 7, 5), K("*", 1, 6),
     K("\\", 0, 6), K("^", 6, 6), {"SP", VIC_KEY_SPACE}},
    {{"F1", VIC_KEY_F1}, {"F3", VIC_KEY_F3}, {"F5", VIC_KEY_F5}, {"F7", VIC_KEY_F7}, {"HM", VIC_KEY_HOME}, {"DL", VIC_KEY_DEL}, {"UP", VIC_KEY_DOWN | WITH_SHIFT},
     {"DN", VIC_KEY_DOWN}, {"LF", VIC_KEY_RIGHT | WITH_SHIFT}, {"RT", VIC_KEY_RIGHT}, {"CR", VIC_KEY_RETURN}},
};
static bool keyboardOpen;
static int keyboardRow = 5, keyboardCol = 10;
static uint8_t held; // SH, CT and C= stay down until the next key: a bit for each, in the order of the row

static void press(int key)
{
    vic_key(key & 0x7F, true);
    if (key & WITH_SHIFT)
        vic_key(VIC_KEY_SHIFT, true);
}

static void keyboard_draw(uint8_t *pixels, int height)
{
    const int cell_w = 19, cell_h = 11, left = (VIC_WIDTH - COLS * cell_w) / 2, top = height - 6 - ROWS * cell_h;
    enum {BLACK = 0, WHITE = 1, BLUE = 6, YELLOW = 7};
    for (int y = -2; y < ROWS * cell_h + 1; y++)
        memset(pixels + (top + y) * VIC_WIDTH + left - 1, BLACK, COLS * cell_w + 1);
    for (int row = 0; row < ROWS; row++)
    {
        for (int col = 0; col < COLS; col++)
        {
            const char *name = keyboard[row][col].name;
            bool here = row == keyboardRow && col == keyboardCol, down = row == 4 && col < 3 && (held >> col & 1);
            uint8_t *cell = pixels + (top + row * cell_h) * VIC_WIDTH + left + col * cell_w;
            for (int y = 0; y < cell_h - 1; y++)
                memset(cell + y * VIC_WIDTH, here ? WHITE : down ? YELLOW : BLUE, cell_w - 1);
            cell += VIC_WIDTH + (cell_w - 1 - strlen(name) * 8) / 2;
            for (; *name; name++, cell += 8)
            {
                int code = *name == '_' ? 31 : *name & 0x3F; // The machine's own number for a letter
                const uint8_t *shape = vic_font() + code * 8;
                for (int y = 0; y < 8; y++)
                    for (int x = 0; x < 8; x++)
                        if (shape[y] & (0x80 >> x))
                            cell[y * VIC_WIDTH + x] = here || down ? BLACK : WHITE;
            }
        }
    }
}

// The keyboard takes the buttons: arrows move, A presses for as long as it is held, B closes
static void keyboard_input(uint32_t joystick)
{
    static const uint8_t holds[3] = {VIC_KEY_SHIFT, VIC_KEY_CTRL, VIC_KEY_CBM};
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
    if (keyboardRow == 4 && keyboardCol < 3)
        held ^= (pressed & RG_KEY_A) ? 1 << keyboardCol : 0;
    else if (joystick & RG_KEY_A)
        press(keyboard[keyboardRow][keyboardCol].key), used = true;
    else if (used)
        used = false, held = 0;
    for (int i = 0; i < 3; i++)
        if (held >> i & 1)
            vic_key(holds[i], true);
    if (pressed & RG_KEY_B)
        keyboardOpen = false, held = 0;
}

// What the START and B buttons can press
static const struct {const char *name; int8_t key;} choices[] = {
    {"F1", VIC_KEY_F1}, {"F3", VIC_KEY_F3}, {"F5", VIC_KEY_F5}, {"F7", VIC_KEY_F7}, {"Space", VIC_KEY_SPACE}, {"Return", VIC_KEY_RETURN},
    {"1", VIC_KEY(0, 0)}, {"2", VIC_KEY(7, 0)}, {"3", VIC_KEY(0, 1)}, {"S", VIC_KEY(5, 1)}, {"Y", VIC_KEY(1, 3)}, {"N", VIC_KEY(3, 4)},
    {"J", VIC_KEY(2, 4)}, {"Shift", VIC_KEY_SHIFT}, {"Run/Stop", VIC_KEY_STOP}, {"Up (jump)", -1},
};

// What the arrows and A stand for: up, down, left, right, fire. For games that only know the keyboard
#define NOTHING -1
static const struct {const char *name; int16_t keys[5];} sticks[] = {
    {"Joystick", {NOTHING, NOTHING, NOTHING, NOTHING, NOTHING}},
    {"I P Shift", {NOTHING, NOTHING, VIC_KEY(1, 4), VIC_KEY(1, 5), VIC_KEY_SHIFT}},
    {"WASD Space", {VIC_KEY(1, 1), VIC_KEY(5, 1), VIC_KEY(2, 1), VIC_KEY(2, 2), VIC_KEY_SPACE}},
    {"Cursor Space", {VIC_KEY_DOWN | WITH_SHIFT, VIC_KEY_DOWN, VIC_KEY_RIGHT | WITH_SHIFT, VIC_KEY_RIGHT, VIC_KEY_SPACE}},
};

static void game_input(uint32_t joystick)
{
    static const struct {uint32_t button; uint8_t bit;} map[] = {
        {RG_KEY_UP, VIC_JOY_UP}, {RG_KEY_DOWN, VIC_JOY_DOWN}, {RG_KEY_LEFT, VIC_JOY_LEFT}, {RG_KEY_RIGHT, VIC_JOY_RIGHT}, {RG_KEY_A, VIC_JOY_FIRE},
    };
    const struct {uint32_t button; int key;} keys[] = {{RG_KEY_START, choices[startKey].key}, {RG_KEY_B, choices[bKey].key}};
    int stick = 0;
    for (size_t i = 0; i < RG_COUNT(keys); i++)
    {
        if ((joystick & keys[i].button) && keys[i].key < 0)
            joystick |= RG_KEY_UP;
        else if (joystick & keys[i].button)
            press(keys[i].key);
    }
    for (size_t i = 0; i < RG_COUNT(map); i++)
    {
        if (!(joystick & map[i].button))
            continue;
        if (stickKeys == 0)
            stick |= map[i].bit;
        else if (sticks[stickKeys].keys[i] != NOTHING)
            press(sticks[stickKeys].keys[i]);
    }
    vic_joystick(stick);
}

// ---- Files ----

static bool load_rom(int which)
{
    // Our names, then VICE's
    static const char *names[VIC_ROM_COUNT][3] = {
        {"basic.rom", "basic", "basic-901486-01.bin"}, {"kernal.rom", "kernal", "kernal.901486-07.bin"}, {"chars.rom", "chargen", "chargen-901460-03.bin"}};
    for (int i = 0; i < 3; i++)
    {
        void *data;
        size_t size;
        char path[RG_PATH_MAX + 1];
        snprintf(path, sizeof(path), "%s/%s", BIOS_FOLDER, names[which][i]);
        if (!rg_storage_exists(path) || !rg_storage_read_file(path, &data, &size, 0))
            continue;
        bool ok = vic_set_rom(which, data, size);
        free(data);
        if (ok)
            return true;
        RG_LOGE("%s has the wrong size: %d bytes", path, (int)size);
    }
    return false;
}

// A cartridge may come as several files, one for each block of memory: "game.20" and "game.a0", or "game-6000.prg" and
// "game-a000.prg". Whichever is picked, the others that lie beside it are put in too
static bool load_cart(const char *path)
{
    static const char *blocks[] = {"20", "40", "60", "70", "a0", "b0"};
    char other[RG_PATH_MAX + 1], part[6];
    int found = 0;
    size_t length = strlen(path), at = 0, digits = 0;
    if (length > 3 && path[length - 3] == '.')
        at = length - 2, digits = 2;
    else
    {
        for (int i = 0; i < 6 && !digits; i++)
        {
            snprintf(part, sizeof(part), "%s00", blocks[i]);
            for (size_t k = strlen(rg_dirname(path)); k + 4 <= length && !digits; k++)
                if (!strncasecmp(path + k, part, 4))
                    at = k, digits = 4;
        }
    }
    for (int i = 0; i < 6 && length <= RG_PATH_MAX; i++)
    {
        void *data;
        size_t size;
        if (!digits && i)
            break;
        strcpy(other, path);
        if (digits)
            memcpy(other + at, blocks[i], 2);
        if (!rg_storage_exists(other) || !rg_storage_read_file(other, &data, &size, 0))
            continue;
        if (vic_file_type(data, size, rg_extension(other)) == VIC_FILE_CART && vic_insert_cart(data, size, rg_extension(other)))
            found++, RG_LOGI("cartridge: %s", other);
        free(data);
    }
    return found > 0;
}

// Starts what the path names, from the beginning, with the memory it was made for
static bool start_game(const char *path)
{
    void *data;
    size_t size;
    if (!rg_storage_read_file(path, &data, &size, 0))
        return rg_gui_alert(_("Error"), "Cannot read this file."), false;
    vic_file_t type = vic_file_type(data, size, rg_extension(path));
    int ram = memories[memory].ram < 0 ? vic_file_ram(type, data, size) : memories[memory].ram;
    vic_reset(vic_rom_standard(), ram < 0 ? 0 : ram);
    bool ok = false, kept = false;
    if (type == VIC_FILE_CART)
        ok = load_cart(path);
    else if (type == VIC_FILE_PRG || type == VIC_FILE_T64)
        ok = vic_start_program(type, data, size);
    else if (type == VIC_FILE_D64)
        kept = vic_insert_disk(data, size), ok = kept && vic_start_disk();
    else if (type == VIC_FILE_TAP && (ok = kept = vic_insert_tape(data, size)))
        vic_start_tape();
    if (!kept)
        free(data);
    RG_LOGI("%s: %d bytes, type %d, memory %d, %s", path, (int)size, type, vic_ram(), vic_standard() == VIC_NTSC ? "NTSC" : "PAL");
    if (!ok)
        rg_gui_alert(_("Error"), "This file is damaged or for\nanother machine.");
    return ok;
}

// ---- What the menus call ----

static bool save_state_handler(const char *filename)
{
    size_t size = vic_state_size();
    uint8_t *data = rg_alloc(size, MEM_SLOW);
    vic_state_save(data);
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
    bool ok = vic_state_load(data, size);
    free(data);
    if (!ok)
        rg_gui_alert(_("Load failed"), "This save comes from another\nversion of the emulator.");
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

static rg_gui_event_t button_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int *which = option->arg ? &startKey : &bKey;
    int next = step(*which, RG_COUNT(choices), event);
    if (next != *which)
        rg_settings_set_number(NS_FILE, option->arg ? SETTING_START : SETTING_B, *which = next);
    strcpy(option->value, choices[*which].name);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t stick_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int next = step(stickKeys, RG_COUNT(sticks), event);
    if (next != stickKeys)
        rg_settings_set_number(NS_FILE, SETTING_STICK, stickKeys = next);
    strcpy(option->value, sticks[stickKeys].name);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t memory_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int next = step(memory, RG_COUNT(memories), event);
    if (next != memory)
        rg_settings_set_number(NS_FILE, SETTING_MEMORY, memory = next);
    strcpy(option->value, memories[memory].name);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t fast_tape_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int next = step(fastTape, 2, event);
    if (next != fastTape)
        rg_settings_set_number(NS_FILE, SETTING_TAPE, fastTape = next);
    strcpy(option->value, fastTape ? _("On") : _("Off"));
    return RG_DIALOG_VOID;
}

static rg_gui_event_t rewind_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event != RG_DIALOG_ENTER)
        return RG_DIALOG_VOID;
    vic_rewind_tape();
    rg_gui_alert("Rewind tape", "The tape is at its start.");
    return RG_DIALOG_REDRAW;
}

static bool is_medium(const char *path) { return rg_extension_match(path, vic_has_tape() ? "tap" : "d64"); }

// The game goes on and finds the other tape or disk
static rg_gui_event_t change_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event != RG_DIALOG_ENTER)
        return RG_DIALOG_VOID;
    char *path = rg_gui_file_picker(option->label, rg_dirname(app->romPath), &is_medium, false, false);
    void *data;
    size_t size;
    if (path && rg_storage_read_file(path, &data, &size, 0))
    {
        if (!(vic_has_tape() ? vic_insert_tape(data, size) : vic_insert_disk(data, size)))
            free(data), rg_gui_alert(option->label, "Cannot open this file.");
    }
    free(path);
    return RG_DIALOG_REDRAW;
}

static void options_handler(rg_gui_option_t *dest)
{
    *dest++ = (rg_gui_option_t){0, "Arrows and A", "-", RG_DIALOG_FLAG_NORMAL, &stick_cb};
    *dest++ = (rg_gui_option_t){1, "START presses", "-", RG_DIALOG_FLAG_NORMAL, &button_cb};
    *dest++ = (rg_gui_option_t){0, "B presses", "-", RG_DIALOG_FLAG_NORMAL, &button_cb};
    *dest++ = (rg_gui_option_t){0, _("Frame skip"), "-", RG_DIALOG_FLAG_NORMAL, &frame_skip_update_cb};
    if (vic_has_tape())
    {
        *dest++ = (rg_gui_option_t){0, "Fast tape", "-", RG_DIALOG_FLAG_NORMAL, &fast_tape_cb};
        *dest++ = (rg_gui_option_t){0, "Rewind tape", NULL, RG_DIALOG_FLAG_NORMAL, &rewind_cb};
        *dest++ = (rg_gui_option_t){0, "Change tape", NULL, RG_DIALOG_FLAG_NORMAL, &change_cb};
    }
    else if (rg_extension_match(app->romPath, "d64"))
        *dest++ = (rg_gui_option_t){0, "Change disk", NULL, RG_DIALOG_FLAG_NORMAL, &change_cb};
    *dest++ = (rg_gui_option_t){0, "Memory", "-", RG_DIALOG_FLAG_NORMAL, &memory_cb}; // From the next reset on
    *dest++ = (rg_gui_option_t)RG_DIALOG_END;
}

void vic20_main(void)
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
        updates[i] = rg_surface_create(VIC_WIDTH, VIC_TALL, RG_PIXEL_PAL565_BE, MEM_SLOW);
        for (int c = 0; c < 256; c++)
        {
            const uint8_t *rgb = vic_colours[c & 15];
            uint16_t v = (rgb[0] >> 3) << 11 | (rgb[1] >> 2) << 5 | rgb[2] >> 3;
            updates[i]->palette[c] = v << 8 | v >> 8;
        }
    }
    currentUpdate = updates[0];
    // A point of the VIC-20 is about one and a half times as wide as high, so the picture is right when it fills the
    // screen. Set once; after that the user's choice counts
    if (!rg_settings_get_number(NS_APP, SETTING_SHAPE, 0))
    {
        rg_display_set_scaling(RG_DISPLAY_SCALING_FULL);
        rg_settings_set_number(NS_APP, SETTING_SHAPE, 1);
    }

    startKey = (unsigned)rg_settings_get_number(NS_FILE, SETTING_START, 0) % RG_COUNT(choices);
    bKey = (unsigned)rg_settings_get_number(NS_FILE, SETTING_B, 4) % RG_COUNT(choices);
    stickKeys = (unsigned)rg_settings_get_number(NS_FILE, SETTING_STICK, 0) % RG_COUNT(sticks);
    memory = (unsigned)rg_settings_get_number(NS_FILE, SETTING_MEMORY, 0) % RG_COUNT(memories);
    fastTape = rg_settings_get_number(NS_FILE, SETTING_TAPE, 1) != 0;

    if (!vic_init(AUDIO_SAMPLE_RATE))
        RG_PANIC("Not enough memory for the VIC-20");
    bool complete = true;
    for (int i = 0; i < VIC_ROM_COUNT; i++)
        complete &= load_rom(i);
    if (!complete)
    {
        rg_gui_alert(_("BIOS file missing!"), "The VIC-20 needs basic.rom,\nkernal.rom and chars.rom in\nretro-go/bios/vic20 on the card.");
        rg_system_exit();
    }
    if (!start_game(app->romPath))
        rg_system_exit();

    if (app->bootFlags & RG_BOOT_RESUME)
        rg_emu_load_state(app->saveSlot);

    rg_system_set_tick_rate(vic_frame_rate());
    frame_skip_init();

    int skipFrames = 0, hurried = 0, silence = 0;
    bool selectBefore = false;

    while (true)
    {
        const int64_t startTime = rg_system_timer();
        uint32_t joystick = rg_input_read_gamepad();
        bool slowFrame = false;
#ifdef VICTEST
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

        vic_keys_release();
        vic_joystick(0);
        bool select = joystick & RG_KEY_SELECT;
        if (select && !selectBefore)
            keyboardOpen = !keyboardOpen, held = 0;
        selectBefore = select;
        if (keyboardOpen)
            keyboard_input(joystick);
        else
            game_input(joystick);

        // While BASIC starts or a tape runs: as fast as it goes, without sound and with one picture in ten
        bool hurry = vic_starting() || (fastTape && vic_tape_running());
        bool drawFrame = hurry ? ++hurried % 10 == 0 : !skipFrames;
#ifdef VICTEST
        drawFrame = selftest_draws();
#endif

        if (drawFrame)
            currentUpdate->height = vic_height();
        vic_run_frame(drawFrame ? currentUpdate->data : NULL);

        if (drawFrame)
        {
            if (keyboardOpen)
                keyboard_draw(currentUpdate->data, currentUpdate->height);
            slowFrame = !rg_display_sync(false);
            rg_display_submit(currentUpdate, 0);
            currentUpdate = updates[currentUpdate == updates[0]];
        }

        static int16_t mono[SAMPLES_MAX]; // Not on the stack: it is small
        static rg_audio_sample_t stereo[SAMPLES_MAX];
        int count = vic_audio(mono, SAMPLES_MAX);
        for (int i = 0; i < count; i++)
            stereo[i].left = stereo[i].right = mono[i];

        int work = rg_system_timer() - startTime;
        rg_system_tick(work);
#ifdef VICTEST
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
        skipFrames = frame_skip_next(skipFrames, work, 1000000 / vic_frame_rate(), drawFrame, slowFrame);
    }
}
