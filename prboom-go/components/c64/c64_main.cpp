// Commodore 64 for Retro-Go: the Frodo Lite core (components/frodo-lite) on a pad with ten buttons.
// Controls, ROM files and limits: docs/lafvin/c64.md
extern "C" {
#include <rg_system.h>
}
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>

#include "sysdeps.h"
#include "main.h"
#include "C64.h"
#include "CIA.h"
#include "Display.h"
#include "IEC.h"
#include "Prefs.h"
#include "1541d64.h"
#include "esp32_platform.h"
#include "c64_keyboard.h"
#include "c64_media.h"

#define SAMPLE_RATE  FRODO_SAMPLE_FREQ
#define SAMPLES      (SAMPLE_RATE / 50)
#define SCREEN_W     VIEW_W
#define SCREEN_H     VIEW_H
#define ROM_FOLDER   RG_BASE_PATH_BIOS "/c64"

C64 *TheC64;
std::string ESP32_AutoStartFile;

static rg_app_t *app;
static rg_surface_t *updates[2];
static rg_surface_t *drawing, *shown; // the VIC draws into one while the other goes to the screen
static C64Keyboard keyboard;
static uint32_t pad;

static int joy_port, button_b, button_start, sid_type;
static bool exact_drive;
static bool fast_tape;

static std::string note;
static int note_frames;

// What a button can stand for besides the joystick
static const struct { const char *name; int code; } button_keys[] = {
    {"SPACE", C64_SPACE}, {"Up (jump)", -1}, {"Fire", -2}, {"F1", C64_F1}, {"F3", C64_F3}, {"F5", C64_F5}, {"F7", C64_F7},
    {"RETURN", C64_RETURN}, {"RUN/STOP", C64_STOP}, {"1", 56}, {"2", 59}, {"Y", 25}, {"N", 39},
};
static const int BUTTON_KEYS = sizeof(button_keys) / sizeof(button_keys[0]);

#ifdef C64_SELFTEST
#include "c64_selftest.h"
#endif

/* What the core asks of the machine (esp32_platform.h) */

void *ESP32_AllocFast(size_t size)
{
    // Falls back to PSRAM by itself when internal RAM has run out
    return rg_alloc(size, MEM_FAST);
}

void *ESP32_AllocSlow(size_t size)
{
    return rg_alloc(size, MEM_SLOW);
}

uint32_t FrodoCRC32(const uint8_t *data, size_t size)
{
    return rg_crc32(0, data, size);
}

uint8_t *FrodoFrameBuffer()
{
    return (uint8_t *)drawing->data;
}

void FrodoNotify(const std::string &text)
{
    RG_LOGI("C64: %s", text.c_str());
    // The fast drive has no processor of its own: a loader that sends it a program cannot work
    if (!exact_drive && text.find("Unsupported drive command") != std::string::npos)
        note = "THIS GAME WANTS EXACT DRIVE (OPTION)";
    else
        note = text;
    note_frames = 150;
}

void FrodoDriveLED(int state)
{
    rg_system_set_indicator(RG_INDICATOR_ACTIVITY_DISK, state == DRVLED_ON);
}

void FrodoPollInput(uint8_t &joystick1, uint8_t &joystick2, uint8_t *key_matrix, uint8_t *rev_matrix)
{
    uint8_t joy = 0xff;

    memset(key_matrix, 0xff, 8);
    memset(rev_matrix, 0xff, 8);

    if (keyboard.open)
        keyboard.set_keys(key_matrix, rev_matrix);
    else
    {
        if (pad & RG_KEY_UP) joy &= ~0x01;
        if (pad & RG_KEY_DOWN) joy &= ~0x02;
        if (pad & RG_KEY_LEFT) joy &= ~0x04;
        if (pad & RG_KEY_RIGHT) joy &= ~0x08;
        if (pad & RG_KEY_A) joy &= ~0x10;
        for (int i = 0; i < 2; ++i)
        {
            if (!(pad & (i ? RG_KEY_START : RG_KEY_B)))
                continue;
            const int code = button_keys[i ? button_start : button_b].code;
            if (code == -1) joy &= ~0x01;
            else if (code == -2) joy &= ~0x10;
            else c64_set_key(key_matrix, rev_matrix, code);
        }
    }
    joystick1 = joy_port == 1 ? joy : 0xff;
    joystick2 = joy_port == 2 ? joy : 0xff;
}

/* Screen */

static void submit(void)
{
    rg_display_submit(shown, 0);
}

// Everything that lies over the C64's picture goes into it just before it is sent
static void draw_overlays(uint8_t *pixels)
{
    if (keyboard.open)
        keyboard.draw(pixels, DISPLAY_X, SCREEN_W, SCREEN_H, TheC64->Char);
    if (note_frames > 0)
        c64_draw_text(pixels, DISPLAY_X, SCREEN_W, keyboard.open && keyboard.at_top ? SCREEN_H - 12 : 2, note.c_str(), TheC64->Char);
}

static void create_surfaces(void)
{
    // Colodore's PAL colours (www.colodore.com), as also used by VICE
    static const uint8_t colours[16][3] = {
        {0x00, 0x00, 0x00}, {0xff, 0xff, 0xff}, {0x81, 0x33, 0x38}, {0x75, 0xce, 0xc8}, {0x8e, 0x3c, 0x97}, {0x56, 0xac, 0x4d},
        {0x2e, 0x2c, 0x9b}, {0xed, 0xf1, 0x71}, {0x8e, 0x50, 0x29}, {0x55, 0x38, 0x00}, {0xc4, 0x6c, 0x71}, {0x4a, 0x4a, 0x4a},
        {0x7b, 0x7b, 0x7b}, {0xa9, 0xff, 0x9f}, {0x70, 0x6d, 0xeb}, {0xb2, 0xb2, 0xb2},
    };
    for (int i = 0; i < 2; ++i)
    {
        updates[i] = rg_surface_create(DISPLAY_X, DISPLAY_Y, RG_PIXEL_PAL565_BE, MEM_SLOW);
        updates[i]->width = SCREEN_W;
        updates[i]->height = SCREEN_H;
        updates[i]->offset = VIEW_Y * updates[i]->stride + VIEW_X;
        for (int c = 0; c < 256; ++c)
        {
            const uint8_t *rgb = colours[c & 15];
            const uint16_t v = (rgb[0] >> 3) << 11 | (rgb[1] >> 2) << 5 | rgb[2] >> 3;
            updates[i]->palette[c] = v << 8 | v >> 8;
        }
    }
    drawing = updates[0];
    shown = updates[1];
}

/* Retro-Go's menus */

static bool save_state_handler(const char *filename)
{
    std::string error;
    TheC64->SyncDisks(true);
    if (TheC64->SaveSnapshot(filename, error))
        return true;
    RG_LOGE("%s", error.c_str());
    return false;
}

static bool load_state_handler(const char *filename)
{
    std::string error;
    ThePrefs.AutoStart = false; // or the core would restart the game first
    if (!TheC64->LoadSnapshot(filename, &ThePrefs, error))
    {
        RG_LOGE("%s", error.c_str());
        return false;
    }
    c64_media_resumed();
    return true;
}

static bool reset_handler(bool hard)
{
    TheC64->SyncDisks(true);
    if (!hard)
    {
        TheC64->Reset();
        return true;
    }
    // Power off and on: this is also when a changed drive setting counts
    std::string error;
    if (!c64_reinsert(TheC64, exact_drive, error))
        FrodoNotify(error);
    c64_restart(TheC64);
    return true;
}

static bool screenshot_handler(const char *filename, int width, int height)
{
    return rg_surface_save_image_file(shown, filename, width, height);
}

static void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW)
        submit();
    else if (event == RG_EVENT_SHUTDOWN || event == RG_EVENT_SLEEP)
        TheC64->SyncDisks(true); // what the game wrote to its disk
}

static int step(rg_gui_event_t event, int value, int count)
{
    return event == RG_DIALOG_PREV ? (value + count - 1) % count : (value + 1) % count;
}

static rg_gui_event_t port_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        joy_port = 3 - joy_port;
        rg_settings_set_number(NS_FILE, "JoyPort", joy_port);
    }
    sprintf(option->value, "%d", joy_port);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t button_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    const bool start = option->arg == 1;
    int &value = start ? button_start : button_b;
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        value = step(event, value, BUTTON_KEYS);
        rg_settings_set_number(NS_FILE, start ? "ButtonStart" : "ButtonB", value);
    }
    strcpy(option->value, button_keys[value].name);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t drive_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        if (ThePrefs.SelectedROMPaths().DriveROMPath.empty())
            rg_gui_alert("Exact drive", "Needs the 1541 ROM file\n(16384 bytes, \"1541\" in its\nname) in retro-go/bios/c64");
        else
        {
            exact_drive = !exact_drive;
            rg_settings_set_number(NS_FILE, "ExactDrive", exact_drive);
        }
        return RG_DIALOG_REDRAW;
    }
    strcpy(option->value, exact_drive ? "On" : "Off");
    if (exact_drive != ThePrefs.Emul1541Proc && !ThePrefs.DrivePath[0].empty())
        strcat(option->value, " at reset");
    return RG_DIALOG_VOID;
}

static rg_gui_event_t sid_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    static const char *names[] = {"Off", "6581", "8580"};
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        sid_type = step(event, sid_type, 3);
        rg_settings_set_number(NS_APP, "SID", sid_type);
        c64_set_sid(TheC64, sid_type);
    }
    strcpy(option->value, names[sid_type]);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t fast_tape_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        fast_tape = !fast_tape;
        rg_settings_set_number(NS_FILE, "FastTape", fast_tape);
    }
    strcpy(option->value, fast_tape ? "On" : "Off");
    return RG_DIALOG_VOID;
}

static rg_gui_event_t rewind_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event != RG_DIALOG_ENTER)
        return RG_DIALOG_VOID;
    c64_change_tape(TheC64, ThePrefs.TapePath);
    FrodoNotify("TAPE AT START");
    return RG_DIALOG_CANCEL;
}

// arg 0 = disk, 1 = tape
static rg_gui_event_t disk_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    const bool tape = option->arg == 1;
    const std::string &path = tape ? ThePrefs.TapePath : ThePrefs.DrivePath[0];
    if (event == RG_DIALOG_ENTER)
    {
        const std::string next = NextDiskImageFile(path);
        if (next.empty() || next == path)
            rg_gui_alert(option->label, "No other side found. The files\nof a game need the same name\nwith a different number or\nletter at the end.");
        else
        {
            if (tape)
                c64_change_tape(TheC64, next);
            else
                c64_change_disk(TheC64, next);
            FrodoNotify((tape ? "TAPE: " : "DISK: ") + next.substr(next.rfind('/') + 1));
            return RG_DIALOG_CANCEL;
        }
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}

static void options_handler(rg_gui_option_t *dest)
{
    *dest++ = (rg_gui_option_t){0, "Joystick port", (char *)"-", RG_DIALOG_FLAG_NORMAL, &port_cb};
    *dest++ = (rg_gui_option_t){0, "B button", (char *)"-", RG_DIALOG_FLAG_NORMAL, &button_cb};
    *dest++ = (rg_gui_option_t){1, "START button", (char *)"-", RG_DIALOG_FLAG_NORMAL, &button_cb};
    *dest++ = (rg_gui_option_t){0, "Exact drive", (char *)"-", RG_DIALOG_FLAG_NORMAL, &drive_cb};
    *dest++ = (rg_gui_option_t){0, "Sound chip", (char *)"-", RG_DIALOG_FLAG_NORMAL, &sid_cb};
    if (!ThePrefs.DrivePath[0].empty())
        *dest++ = (rg_gui_option_t){0, "Next disk", NULL, RG_DIALOG_FLAG_NORMAL, &disk_cb};
    if (!ThePrefs.TapePath.empty())
    {
        *dest++ = (rg_gui_option_t){0, "Fast tape", (char *)"-", RG_DIALOG_FLAG_NORMAL, &fast_tape_cb};
        *dest++ = (rg_gui_option_t){1, "Next tape", NULL, RG_DIALOG_FLAG_NORMAL, &disk_cb};
        *dest++ = (rg_gui_option_t){0, "Rewind tape", NULL, RG_DIALOG_FLAG_NORMAL, &rewind_cb};
    }
    *dest++ = (rg_gui_option_t)RG_DIALOG_END;
}

/* The game loop */

static int left_out; // pictures left out for each one shown in the last second, rounded, for the menu's top line

static void read_pad(void)
{
    static uint32_t last;
    const uint32_t now = rg_input_read_gamepad();
    const uint32_t fresh = now & ~last;
    last = now;

    if (fresh & (RG_KEY_MENU | RG_KEY_OPTION))
    {
        app->frameskip = left_out; // the menu's top line shows it; run() sets it back
        if (fresh & RG_KEY_MENU)
            rg_gui_game_menu();
        else
            rg_gui_options_menu();
        last = RG_KEY_ALL; // what closed the menu is not meant for the game
        pad = 0;
        return;
    }
    if (fresh & RG_KEY_SELECT)
    {
        keyboard.open = !keyboard.open;
        keyboard.latched = 0;
        keyboard.pressed = -1;
    }
    if (keyboard.open)
    {
        if (fresh & RG_KEY_START)
            keyboard.at_top = !keyboard.at_top;
        if (keyboard.update(now & RG_KEY_UP, now & RG_KEY_DOWN, now & RG_KEY_LEFT, now & RG_KEY_RIGHT, now & RG_KEY_A, now & RG_KEY_B))
            TheC64->NMI();
    }
    pad = now;
}

// Once a second, with Log set to debug: microseconds per frame, and what they went to
static void log_split(int busy, bool drawn)
{
    static int frames, pictures, total, worst;
    total += busy;
    worst = std::max(worst, busy);
    pictures += drawn;
    if (++frames < 50)
        return;
    left_out = (frames - pictures + pictures / 2) / std::max(pictures, 1);
    auto &c = TheC64->clocks;
    const uint32_t per_us = 240 * frames;
    // Not RG_LOGD: that is empty in release builds
    rg_system_log(RG_LOG_DEBUG, "c64", "split: %d us a frame, worst %d: 6510 %d, VIC %d, SID %d; drawn %d of %d", total / frames, worst,
                  (int)(c.cpu / per_us), (int)(c.vic / per_us), (int)(c.sid / per_us), pictures, frames);
    c = {};
    frames = pictures = total = worst = 0;
}

static void run(void)
{
    // Nine sound buffers, 50 ms, for the usual four. While one plays, the other three hold 540 samples, fewer than the
    // 640 of a frame: every submission had to wait, also in a frame that was late.
    rg_audio_set_largest_submit(2 * SAMPLES);

    // Not static: that would take memory from Doom, which shares this app
    int16_t *mono = (int16_t *)rg_alloc(SAMPLES * sizeof(int16_t), MEM_FAST);
    rg_audio_frame_t *stereo = (rg_audio_frame_t *)rg_alloc(SAMPLES * sizeof(rg_audio_frame_t), MEM_FAST);
    int skipped = 0, silence = 0;
    int ahead = 0; // how many microseconds of sound are queued beyond one frame, at a guess

    for (int frame = 1;; ++frame)
    {
        read_pad();
#ifdef C64_SELFTEST
        pad = c64_selftest_keys(frame);
#endif
        const int64_t start = rg_system_timer();

        // While a tape loads: as fast as it goes, without sound and with one picture in ten
        const bool hurry = fast_tape && TheC64->TapeLoading();
        // Otherwise a frame that is late leaves its picture out, up to three in a row
        const bool draw = hurry ? skipped >= 9 : (ahead > -5000 || skipped >= 3);
        TheC64->SkipPicture(!draw);

        c64_media_frame(TheC64, frame);
        TheC64->EmulateFrame(mono, SAMPLES);
#ifdef C64_SELFTEST
        c64_selftest_frame(frame, (const uint8_t *)drawing->data, mono, SAMPLES, (int)(rg_system_timer() - start));
#endif

        if (note_frames > 0)
            --note_frames;
        // (or, below, one that finds the screen still busy with the picture before)
        if (TheC64->TakeFrame() && draw && (rg_display_sync(false) || skipped >= 4))
        {
            draw_overlays((uint8_t *)drawing->data + drawing->offset);
            shown = drawing;
            drawing = updates[drawing == updates[0]];
            submit();
            skipped = 0;
        }
        else
            ++skipped;

        const int busy = rg_system_timer() - start;
        rg_system_tick(busy);
        ahead = std::min(std::max(ahead + app->frameTime - busy, -40000), 20000);
        log_split(busy, skipped == 0);
        app->frameskip = -1; // pictures are left out by the rule above, not by the system's

        // Without new samples the sound hardware repeats its last ones: leave it with silence
        if (!hurry)
            silence = 0;
        else if (++silence <= 3)
            memset(mono, 0, SAMPLES * sizeof(int16_t));
        else
        {
            if (skipped == 0)
                rg_task_delay(1); // nothing else here waits: let the system's own tasks run
            continue;
        }

        for (int i = 0; i < SAMPLES; ++i)
            stereo[i].left = stereo[i].right = mono[i];
        rg_audio_submit(stereo, SAMPLES); // waits for room in the sound buffer: this sets the speed
    }
}

extern "C" void c64_main(void)
{
    static rg_handlers_t handlers;
    handlers.loadState = &load_state_handler;
    handlers.saveState = &save_state_handler;
    handlers.reset = &reset_handler;
    handlers.screenshot = &screenshot_handler;
    handlers.event = &event_handler;
    handlers.options = &options_handler;

    app = rg_system_reinit(SAMPLE_RATE, &handlers, NULL);
    rg_system_set_tick_rate(50);

    joy_port = rg_settings_get_number(NS_FILE, "JoyPort", 2) == 1 ? 1 : 2;
    button_b = (unsigned)rg_settings_get_number(NS_FILE, "ButtonB", 0) % BUTTON_KEYS;
    button_start = (unsigned)rg_settings_get_number(NS_FILE, "ButtonStart", 3) % BUTTON_KEYS;
    sid_type = (unsigned)rg_settings_get_number(NS_APP, "SID", SIDTYPE_DIGITAL_6581) % 3;
    fast_tape = rg_settings_get_number(NS_FILE, "FastTape", 1);
    exact_drive = rg_settings_get_number(NS_FILE, "ExactDrive", 0);

    ROMPaths roms;
    std::string text;
    if (!c64_find_roms(ROM_FOLDER, roms, text))
    {
        text = "The C64 needs its ROM files in\nretro-go/bios/c64\nNot found: " + text;
        rg_gui_alert("ROM files missing", text.c_str());
        rg_system_exit();
    }
    ThePrefs.ROMSetDefs["user"] = roms;
    ThePrefs.ROMSet = "user";
    ThePrefs.FastReset = true;
    ThePrefs.SIDType = sid_type;

    if (!c64_insert(app->romPath ? app->romPath : "", exact_drive, text))
    {
        rg_gui_alert("Can't start this file", text.c_str());
        rg_system_exit();
    }

    create_surfaces();   // the VIC asks for its buffer at once
    TheC64 = new C64;
    TheC64->Run();

    if (app->bootFlags & RG_BOOT_RESUME)
        rg_emu_load_state(app->saveSlot);

    run();
}
