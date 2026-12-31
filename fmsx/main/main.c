// MSX and MSX2: the kit's side of the emulator in components/msx.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <rg_system.h>
#include <stdlib.h>
#include <string.h>

#include "frame_skip.h"
#include "msx.h"

#define AUDIO_SAMPLE_RATE (32000)
#define SAMPLES_MAX       (AUDIO_SAMPLE_RATE / 50 + 32)
#define BIOS_FOLDER       RG_BASE_PATH_BIOS "/msx"

void zx_main(void);
void vic20_main(void);

static rg_app_t *app;
static rg_surface_t *updates[2];
static rg_surface_t *currentUpdate;

static const char *SETTING_INPUT = "Input";
static const char *SETTING_CROP = "Crop";
static const char *SETTING_START = "StartKey";
static const char *SETTING_B = "BKey";
static const char *SETTING_MACHINE = "Machine";
static const char *SETTING_MAPPER = "Mapper";

enum {INPUT_JOYSTICK, INPUT_KEYBOARD, INPUT_BOTH, INPUT_COUNT};
static int input, crop, startKey, bKey, machine, mapper;

#ifdef MSXTEST
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "msx_selftest.h"
#endif

// ---- Keyboard ----

typedef struct
{
    const char *name;
    uint8_t key;
} kbd_key_t;
#define L(c) {#c, 0xFF}
static const kbd_key_t keyboard[6][12] = {
    {{"ESC", MSX_KEY_ESC}, {"F1", MSX_KEY_F1}, {"F2", MSX_KEY_F2}, {"F3", MSX_KEY_F3}, {"F4", MSX_KEY_F4}, {"F5", MSX_KEY_F5},
     {"SEL", MSX_KEY_SELECT}, {"STP", MSX_KEY_STOP}, {"HOM", MSX_KEY_HOME}, {"INS", MSX_KEY_INS}, {"DEL", MSX_KEY_DEL}, {"BS", MSX_KEY_BS}},
    {{"1", 1}, {"2", 2}, {"3", 3}, {"4", 4}, {"5", 5}, {"6", 6}, {"7", 7}, {"8", MSX_KEY_8}, {"9", MSX_KEY_9}, {"0", 0},
     {"-", MSX_KEY_MINUS}, {"=", MSX_KEY_EQUALS}},
    {{"TAB", MSX_KEY_TAB}, L(Q), L(W), L(E), L(R), L(T), L(Y), L(U), L(I), L(O), L(P), {"[", MSX_KEY_BRACKET_LEFT}},
    {{"CTL", MSX_KEY_CTRL}, L(A), L(S), L(D), L(F), L(G), L(H), L(J), L(K), L(L), {";", MSX_KEY_SEMICOLON}, {"RET", MSX_KEY_RETURN}},
    {{"SHF", MSX_KEY_SHIFT}, L(Z), L(X), L(C), L(V), L(B), L(N), L(M), {",", MSX_KEY_COMMA}, {".", MSX_KEY_PERIOD},
     {"/", MSX_KEY_SLASH}, {"'", MSX_KEY_QUOTE}},
    {{"CAP", MSX_KEY_CAPS}, {"GRA", MSX_KEY_GRAPH}, {"COD", MSX_KEY_CODE}, {"SPC", MSX_KEY_SPACE}, {"SPC", MSX_KEY_SPACE},
     {"SPC", MSX_KEY_SPACE}, {"SPC", MSX_KEY_SPACE}, {"SPC", MSX_KEY_SPACE}, {"`", MSX_KEY_BACKQUOTE}, {"\\", MSX_KEY_BACKSLASH},
     {"]", MSX_KEY_BRACKET_RIGHT}, {"DED", MSX_KEY_DEAD}},
};
#undef L
static bool keyboardOpen;
static int keyboardRow = 3, keyboardCol = 5;
static uint32_t keyboardHeld; // Shift, Ctrl, Graph and Code stay down until the next key, one bit each
static const uint8_t *font;   // The BIOS's own 8x8 letters

static int key_at(int row, int col)
{
    const kbd_key_t *k = &keyboard[row][col];
    return k->key == 0xFF ? MSX_KEY_LETTER(k->name[0]) : k->key;
}

static int held_bit(int key) // -1: not one of those that stay down
{
    return key == MSX_KEY_SHIFT ? 0 : key == MSX_KEY_CTRL ? 1 : key == MSX_KEY_GRAPH ? 2 : key == MSX_KEY_CODE ? 3 : -1;
}

static void keyboard_draw(rg_surface_t *s)
{
    const int cell_w = 21, cell_h = 11, left = 2, top = MSX_HEIGHT - 24 - 6 * cell_h;
    const uint16_t white = 0xFFFF, black = 0, yellow = 0xE0FF, blue = 0x1000; // High byte first
    for (int y = -2; y < 6 * cell_h + 1; y++)
    {
        uint16_t *line = (uint16_t *)s->data + (top + y) * MSX_WIDTH;
        for (int x = left - 2; x < left + 12 * cell_w + 1; x++)
            line[x] = blue;
    }
    for (int row = 0; row < 6; row++)
    {
        for (int col = 0; col < 12; col++)
        {
            const char *name = keyboard[row][col].name;
            int bit = held_bit(key_at(row, col)), length = strlen(name);
            bool here = row == keyboardRow && col == keyboardCol, held = bit >= 0 && (keyboardHeld & (1 << bit));
            uint16_t back = here ? white : held ? yellow : blue, front = here || held ? black : white;
            uint16_t *cell = (uint16_t *)s->data + (top + row * cell_h) * MSX_WIDTH + left + col * cell_w;
            for (int y = 0; y < cell_h - 1; y++)
                for (int x = 0; x < cell_w - 1; x++)
                    cell[y * MSX_WIDTH + x] = back;
            cell += MSX_WIDTH + (cell_w - 1 - length * 6) / 2 + 1;
            for (int i = 0; i < length; i++, cell += 6)
                for (int y = 0; y < 8; y++)
                    for (int x = 0; x < 6; x++)
                        if (font[name[i] * 8 + y] & (0x80 >> x))
                            cell[y * MSX_WIDTH + x] = front;
        }
    }
}

// The keyboard takes the buttons: arrows move, A presses for as long as it is held, B closes
static void keyboard_input(uint32_t joystick)
{
    static int64_t next;
    static uint32_t before;
    uint32_t pressed = joystick & ~before, arrows = RG_KEY_UP | RG_KEY_DOWN | RG_KEY_LEFT | RG_KEY_RIGHT;
    before = joystick;
    if ((joystick & arrows) && ((pressed & arrows) || rg_system_timer() > next))
    {
        keyboardCol += (joystick & RG_KEY_RIGHT) ? 1 : (joystick & RG_KEY_LEFT) ? 11 : 0;
        keyboardRow += (joystick & RG_KEY_DOWN) ? 1 : (joystick & RG_KEY_UP) ? 5 : 0;
        keyboardCol %= 12, keyboardRow %= 6;
        next = rg_system_timer() + ((pressed & arrows) ? 350000 : 100000);
    }
    static const uint8_t held[] = {MSX_KEY_SHIFT, MSX_KEY_CTRL, MSX_KEY_GRAPH, MSX_KEY_CODE};
    static bool used;
    int key = key_at(keyboardRow, keyboardCol), bit = held_bit(key);
    if (bit >= 0)
    {
        if (pressed & RG_KEY_A)
            keyboardHeld ^= 1 << bit;
    }
    else if (joystick & RG_KEY_A)
        msx_key(key, true), used = true;
    else if (used)
        used = false, keyboardHeld = 0;
    for (int i = 0; i < 4; i++)
        if (keyboardHeld & (1 << i))
            msx_key(held[i], true);
    if (pressed & RG_KEY_B)
        keyboardOpen = false, keyboardHeld = 0;
}

// What the START and B buttons can press
static const struct {const char *name; uint8_t key;} choices[] = {
    {"F1", MSX_KEY_F1}, {"F5", MSX_KEY_F5}, {"1", 1}, {"Return", MSX_KEY_RETURN}, {"Esc", MSX_KEY_ESC},
    {"Stop", MSX_KEY_STOP}, {"Select", MSX_KEY_SELECT}, {"Graph", MSX_KEY_GRAPH}, {"Shift", MSX_KEY_SHIFT},
    {"N", MSX_KEY_LETTER('N')}, {"M", MSX_KEY_LETTER('M')}, {"X", MSX_KEY_LETTER('X')}, {"Z", MSX_KEY_LETTER('Z')},
};

static void game_input(uint32_t joystick)
{
    static const struct {uint32_t button; uint8_t pad, key;} map[] = {
        {RG_KEY_UP, MSX_PAD_UP, MSX_KEY_UP}, {RG_KEY_DOWN, MSX_PAD_DOWN, MSX_KEY_DOWN},
        {RG_KEY_LEFT, MSX_PAD_LEFT, MSX_KEY_LEFT}, {RG_KEY_RIGHT, MSX_PAD_RIGHT, MSX_KEY_RIGHT},
        {RG_KEY_A, MSX_PAD_A, MSX_KEY_SPACE},
    };
    int pad = 0;
    for (size_t i = 0; i < RG_COUNT(map); i++)
    {
        if (!(joystick & map[i].button))
            continue;
        pad |= map[i].pad;
        if (input != INPUT_JOYSTICK)
            msx_key(map[i].key, true);
    }
    if (joystick & RG_KEY_B)
    {
        pad |= MSX_PAD_B;
        if (input != INPUT_JOYSTICK)
            msx_key(choices[bKey].key, true);
    }
    if (joystick & RG_KEY_START)
        msx_key(choices[startKey].key, true);
    msx_pad(0, input == INPUT_KEYBOARD ? 0 : pad);
}

// ---- Files ----

static uint8_t *load_bios(int which, const char *name, size_t least)
{
    char path[RG_PATH_MAX + 1];
    void *data;
    size_t size;
    snprintf(path, sizeof(path), "%s/%s", BIOS_FOLDER, name);
    if (!rg_storage_exists(path) || !rg_storage_read_file(path, &data, &size, 0))
        return NULL;
    if (size < least)
    {
        RG_LOGE("%s is only %d bytes", path, (int)size);
        free(data);
        return NULL;
    }
    RG_LOGI("BIOS: %s", path);
    msx_set_bios(which, data, size);
    return data;
}

// C-BIOS has its start-up picture in a file of its own, 16 KB behind the BIOS
static uint8_t *load_cbios2(void)
{
    uint8_t *rom = load_bios(MSX_BIOS_MAIN, "cbios_main_msx2.rom", 0x8000), *both;
    void *picture;
    size_t size;
    if (!rom || !load_bios(MSX_BIOS_SUB, "cbios_sub.rom", 0x4000))
        return NULL;
    if (!rg_storage_read_file(BIOS_FOLDER "/cbios_logo_msx2.rom", &picture, &size, 0))
        return rom;
    both = rg_alloc(0xC000, MEM_SLOW);
    memcpy(both, rom, 0x8000);
    memset(both + 0x8000, 0xFF, 0x4000);
    memcpy(both + 0x8000, picture, RG_MIN(size, 0x4000));
    free(picture), free(rom);
    msx_set_bios(MSX_BIOS_MAIN, both, 0xC000);
    return both;
}

// Real MSX files first, then C-BIOS, which is free but starts cartridges only
static bool load_machine(bool with_disk)
{
    uint8_t *rom = NULL;
    if (machine == 0)
    {
        rom = load_bios(MSX_BIOS_MAIN, "MSX2.ROM", 0x8000);
        if (rom && !load_bios(MSX_BIOS_SUB, "MSX2EXT.ROM", 0x4000))
            free(rom), rom = NULL;
    }
    if (!rom)
        rom = load_bios(MSX_BIOS_MAIN, "MSX.ROM", 0x8000);
    if (!rom && !with_disk)
        rom = load_cbios2();
    if (!rom)
    {
        rg_gui_alert(_("BIOS file missing!"), "MSX games need MSX2.ROM and\nMSX2EXT.ROM, or MSX.ROM, in\nretro-go/bios/msx on the card.");
        return false;
    }
    // Only for disks: with a disk drive fitted, old cartridges find too little memory
    if (with_disk && !load_bios(MSX_BIOS_DISK, "DISK.ROM", 0x4000))
    {
        rg_gui_alert(_("BIOS file missing!"), "MSX disks need DISK.ROM in\nretro-go/bios/msx on the card.");
        return false;
    }
    font = rom + (rom[4] | (rom[5] << 8)) % 0x7800; // The BIOS says at 0004h where its letters are
    return true;
}

static FILE *diskFile;

static bool disk_io(void *file, uint32_t sector, uint8_t *data, bool write)
{
    if (fseek(file, sector * 512, SEEK_SET))
        return false;
    if (!write)
        return fread(data, 512, 1, file) == 1;
    return fwrite(data, 512, 1, file) == 1 && fflush(file) == 0;
}

static bool insert_disk(const char *path)
{
    FILE *file = fopen(path, "r+b");
    if (!file)
        file = fopen(path, "rb");
    if (!file)
        return false;
    fseek(file, 0, SEEK_END);
    msx_set_disk(file, ftell(file) / 512, &disk_io);
    if (diskFile)
        fclose(diskFile);
    diskFile = file;
    return true;
}

static char *sramPath;
static int sramTimer;

static void sram_save(void)
{
    size_t size;
    uint8_t *data = msx_sram(&size);
    sramTimer = 0;
    if (data && sramPath && !rg_storage_write_file(sramPath, data, size, RG_FILE_ATOMIC_WRITE))
        RG_LOGE("Cannot write %s", sramPath);
}

static void sram_load(void)
{
    size_t size, have;
    uint8_t *data = msx_sram(&size);
    void *saved;
    sramPath = rg_emu_get_path(RG_PATH_SAVE_SRAM, app->romPath);
    if (!data || !rg_storage_read_file(sramPath, &saved, &have, 0))
        return;
    memcpy(data, saved, RG_MIN(size, have));
    free(saved);
}

// ---- What the menus call ----

// The firmware used fMSX before. Its saves have the same names and cannot be loaded here
static bool is_fmsx_state(const char *filename)
{
    char start[5] = {0};
    FILE *file = fopen(filename, "rb");
    if (!file)
        return false;
    bool found = fread(start, sizeof(start), 1, file) == 1 && memcmp(start, "STE\032\003", sizeof(start)) == 0;
    fclose(file);
    return found;
}

// A new save would take the old one's place: the old one stays on the card as <name>.fmsx
static bool keep_fmsx_state(const char *filename)
{
    char old[RG_PATH_MAX + 8], kept[RG_PATH_MAX + 16];
    snprintf(old, sizeof(old), "%s", filename); // This is <name>.new, see rg_emu_save_state
    char *ext = strrchr(old, '.');
    if (!ext || strcmp(ext, ".new"))
        return true;
    *ext = 0;
    if (!is_fmsx_state(old))
        return true;
    snprintf(kept, sizeof(kept), "%s.fmsx", old);
    return !rg_storage_exists(kept) && rename(old, kept) == 0;
}

static bool save_state_handler(const char *filename)
{
    if (!keep_fmsx_state(filename))
        return false;
    size_t size = msx_state_size();
    uint8_t *data = rg_alloc(size, MEM_SLOW);
    msx_state_save(data);
    bool ok = rg_storage_write_file(filename, data, size, 0);
    free(data);
    if (sramTimer)
        sram_save();
    return ok;
}

static bool load_state_handler(const char *filename)
{
    void *data;
    size_t size;
    if (!rg_storage_read_file(filename, &data, &size, 0))
        return false;
    bool ok = msx_state_load(data, size);
    free(data);
    if (!ok)
        rg_gui_alert(_("Load failed"), is_fmsx_state(filename)
            ? "This save is from the old MSX\nemulator (fMSX). It stays on\nthe card."
            : "This save comes from another\nversion of the MSX emulator.");
    return ok;
}

static bool reset_handler(bool hard)
{
    msx_reset();
    return true;
}

static bool screenshot_handler(const char *filename, int width, int height)
{
    return rg_surface_save_image_file(currentUpdate, filename, width, height);
}

static void submit_picture(void)
{
    int cut = !crop ? 0 : msx_lines() == 212 ? 8 : 18;
    currentUpdate->offset = cut * currentUpdate->stride;
    currentUpdate->height = MSX_HEIGHT - cut * 2;
    rg_display_submit(currentUpdate, 0);
}

static void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW)
        submit_picture();
    else if ((event == RG_EVENT_SHUTDOWN || event == RG_EVENT_SLEEP) && sramTimer)
        sram_save();
}

static int step(int value, int count, rg_gui_event_t event)
{
    return event == RG_DIALOG_PREV ? (value + count - 1) % count : event == RG_DIALOG_NEXT ? (value + 1) % count : value;
}

static rg_gui_event_t input_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int next = step(input, INPUT_COUNT, event);
    if (next != input)
        rg_settings_set_number(NS_APP, SETTING_INPUT, input = next);
    strcpy(option->value, input == INPUT_JOYSTICK ? _("Joystick") : input == INPUT_KEYBOARD ? _("Keyboard") : "Both");
    return RG_DIALOG_VOID;
}

static rg_gui_event_t crop_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int next = step(crop, 2, event);
    strcpy(option->value, next ? _("On") : _("Off"));
    if (next == crop)
        return RG_DIALOG_VOID;
    rg_settings_set_number(NS_APP, SETTING_CROP, crop = next);
    return RG_DIALOG_REDRAW;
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
    int next = step(machine, 2, event);
    if (next != machine)
        rg_settings_set_number(NS_FILE, SETTING_MACHINE, machine = next);
    strcpy(option->value, machine ? "MSX" : "MSX2");
    return RG_DIALOG_VOID;
}

static rg_gui_event_t mapper_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int next = step(mapper, MSX_MAPPER_COUNT, event);
    if (next != mapper)
        rg_settings_set_number(NS_FILE, SETTING_MAPPER, mapper = next);
    if (mapper)
        strcpy(option->value, msx_mapper_names[mapper]);
    else
        sprintf(option->value, "Auto (%s)", msx_mapper_names[msx_cart_mapper()]);
    return RG_DIALOG_VOID;
}

static bool is_disk(const char *path) { return rg_extension_match(path, "dsk"); }

static rg_gui_event_t disk_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        char *path = rg_gui_file_picker("Change disk", rg_dirname(app->romPath), &is_disk, false, false);
        if (path && !insert_disk(path))
            rg_gui_alert("Change disk", "Cannot open this file.");
        free(path);
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}

static void options_handler(rg_gui_option_t *dest)
{
    if (diskFile)
        *dest++ = (rg_gui_option_t){0, "Change disk", NULL, RG_DIALOG_FLAG_NORMAL, &disk_cb};
    *dest++ = (rg_gui_option_t){0, _("Input"), "-", RG_DIALOG_FLAG_NORMAL, &input_cb};
    *dest++ = (rg_gui_option_t){1, "START presses", "-", RG_DIALOG_FLAG_NORMAL, &button_cb};
    *dest++ = (rg_gui_option_t){0, "B presses", "-", RG_DIALOG_FLAG_NORMAL, &button_cb};
    *dest++ = (rg_gui_option_t){0, _("Crop"), "-", RG_DIALOG_FLAG_NORMAL, &crop_cb};
    *dest++ = (rg_gui_option_t){0, _("Frame skip"), "-", RG_DIALOG_FLAG_NORMAL, &frame_skip_update_cb};
    // These two count from the next start of the game
    *dest++ = (rg_gui_option_t){0, "Machine", "-", RG_DIALOG_FLAG_NORMAL, &machine_cb};
    if (!diskFile)
        *dest++ = (rg_gui_option_t){0, "Cartridge", "-", RG_DIALOG_FLAG_NORMAL, &mapper_cb};
    *dest++ = (rg_gui_option_t)RG_DIALOG_END;
}

void app_main(void)
{
    const rg_handlers_t handlers = {
        .loadState = &load_state_handler,
        .saveState = &save_state_handler,
        .reset = &reset_handler,
        .screenshot = &screenshot_handler,
        .event = &event_handler,
        .options = &options_handler,
    };

    app = rg_system_init(AUDIO_SAMPLE_RATE, &handlers, NULL);
    if (strcmp(app->configNs, "zx") == 0)
        zx_main(); // main_zx.c. Does not return
    if (strcmp(app->configNs, "vic20") == 0)
        vic20_main(); // main_vic20.c. Nor does this
#ifdef MSXTEST
    selftest_take_memory();
#endif

    updates[0] = rg_surface_create(MSX_WIDTH, MSX_HEIGHT, RG_PIXEL_565_BE, MEM_FAST);
    updates[1] = rg_surface_create(MSX_WIDTH, MSX_HEIGHT, RG_PIXEL_565_BE, MEM_FAST);
    currentUpdate = updates[0];

    input = RG_MIN((unsigned)rg_settings_get_number(NS_APP, SETTING_INPUT, INPUT_BOTH), INPUT_COUNT - 1);
    crop = rg_settings_get_number(NS_APP, SETTING_CROP, 0) != 0;
    startKey = (unsigned)rg_settings_get_number(NS_FILE, SETTING_START, 0) % RG_COUNT(choices);
    bKey = (unsigned)rg_settings_get_number(NS_FILE, SETTING_B, 3) % RG_COUNT(choices);
    machine = (unsigned)rg_settings_get_number(NS_FILE, SETTING_MACHINE, 0) % 2;
    mapper = (unsigned)rg_settings_get_number(NS_FILE, SETTING_MAPPER, 0) % MSX_MAPPER_COUNT;

    if (!msx_init(AUDIO_SAMPLE_RATE))
        RG_PANIC("Not enough memory for the MSX");

    bool disk = is_disk(app->romPath);
    if (!load_machine(disk))
        rg_system_exit();

    if (disk)
    {
        if (!insert_disk(app->romPath))
            RG_PANIC("Disk file loading failed!");
    }
    else
    {
        void *data;
        size_t size;
        if (!rg_storage_read_file(app->romPath, &data, &size, 0))
            RG_PANIC("ROM file loading failed!");
        msx_set_cart(data, size, mapper);
        RG_LOGI("Cartridge: %d KB, %s", (int)(size / 1024), msx_mapper_names[msx_cart_mapper()]);
        sram_load();
    }
    msx_reset();

    if (app->bootFlags & RG_BOOT_RESUME)
        rg_emu_load_state(app->saveSlot);

    frame_skip_init();

    int skipFrames = 0, rate = 0;
    bool selectBefore = false;

    while (true)
    {
        const int64_t startTime = rg_system_timer();
        uint32_t joystick = rg_input_read_gamepad();
        bool drawFrame = !skipFrames, slowFrame = false;
#ifdef MSXTEST
        joystick = selftest_buttons();
        drawFrame = st_frame % 2 || st_frame % 50 == 0 || st_frame % 10 == 9;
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

        msx_keys_release();
        msx_pad(0, 0);
        bool select = joystick & RG_KEY_SELECT;
        if (select && !selectBefore)
            keyboardOpen = !keyboardOpen, keyboardHeld = 0;
        selectBefore = select;
        if (keyboardOpen)
            keyboard_input(joystick);
        else
            game_input(joystick);

        if (msx_frame_rate() != rate)
            rg_system_set_tick_rate(rate = msx_frame_rate());

        msx_run_frame(drawFrame ? currentUpdate->data : NULL);

        if (drawFrame)
        {
            if (keyboardOpen)
                keyboard_draw(currentUpdate);
            slowFrame = !rg_display_sync(false);
            submit_picture();
            currentUpdate = updates[currentUpdate == updates[0]];
        }

        static int16_t mono[SAMPLES_MAX]; // Not on the stack: it is small
        static rg_audio_sample_t stereo[SAMPLES_MAX];
        int count = msx_audio(mono, SAMPLES_MAX);
        for (int i = 0; i < count; i++)
            stereo[i].left = stereo[i].right = mono[i];

        if (msx_sram_changed())
            sramTimer = rate; // Written once the game has left it alone for a second
        else if (sramTimer && !--sramTimer)
            sram_save();

        int work = rg_system_timer() - startTime;
        rg_system_tick(work);
#ifdef MSXTEST
        selftest_frame(updates[currentUpdate == updates[0]], drawFrame, work);
#endif
        rg_audio_submit(stereo, count); // The sound sets the pace
        skipFrames = frame_skip_next(skipFrames, work, 1000000 / rate, drawFrame, slowFrame);
    }
}
