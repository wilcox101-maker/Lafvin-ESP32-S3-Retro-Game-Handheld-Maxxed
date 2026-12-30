// Space Cadet pinball (retro-core/components/pinball) on the kit. The game's own data files are read from the
// folder of the file picked in the launcher (roms/pin/PINBALL.DAT). Guide: docs/lafvin/pinball.md.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0 (this file); the engine is MIT.
#include "shared.h"

#if defined(CONFIG_IDF_TARGET_ESP32S3)

#include <spacecadet.h>
#include <stdlib.h>

#define PIN_SAMPLE_RATE 22050 // The game's sound files are 22050 Hz and 11025 Hz

static rg_app_t *app;
static rg_surface_t *updates[2];
static rg_surface_t *currentUpdate;
// One 60th of a second of sound, and a little over
static int16_t mono[PIN_SAMPLE_RATE / 60 + 8];
static rg_audio_sample_t mixbuffer[PIN_SAMPLE_RATE / 60 + 8];

void pin_fatal(const char *message)
{
    rg_gui_alert(_("Pinball"), message);
    rg_system_exit();
}

static void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW)
        rg_display_submit(currentUpdate, 0);
}

static const char *SETTING_MUSIC = "music";

static rg_gui_event_t music_cb(rg_gui_option_t *opt, rg_gui_event_t event)
{
    bool on = rg_settings_get_number(NS_APP, SETTING_MUSIC, 1);
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT || event == RG_DIALOG_ENTER)
    {
        on = !on;
        rg_settings_set_number(NS_APP, SETTING_MUSIC, on);
        pin_music_enable(on);
    }
    strcpy(opt->value, !pin_has_music() ? _("No music file") : on ? _("On") : _("Off"));
    return RG_DIALOG_VOID;
}

// The five best scores are kept in the settings, one list for each table file (PINBALL.DAT, CADET.DAT)
static const char *score_key(int place)
{
    static char key[48];
    snprintf(key, sizeof(key), "best.%.32s.%d", rg_basename(app->romPath), place);
    return key;
}

static void scores_load(void)
{
    for (int i = 0; i < 5; i++)
        pin_set_high_score(i, rg_settings_get_number(NS_APP, score_key(i), 0));
}

static void scores_save(void)
{
    for (int i = 0; i < 5; i++)
        rg_settings_set_number(NS_APP, score_key(i), pin_high_score(i));
    rg_settings_commit();
}

static rg_gui_event_t scores_cb(rg_gui_option_t *opt, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        char lines[5][16];
        rg_gui_option_t rows[6];
        for (int i = 0; i < 5; i++)
        {
            int score = pin_high_score(i);
            if (score > 0)
                snprintf(lines[i], sizeof(lines[i]), "%d", score);
            else
                strcpy(lines[i], "-");
            rows[i] = (rg_gui_option_t){0, (const char *[]){"1", "2", "3", "4", "5"}[i], lines[i], RG_DIALOG_FLAG_NORMAL, NULL};
        }
        rows[5] = (rg_gui_option_t)RG_DIALOG_END;
        rg_gui_dialog(opt->label, rows, 0);
    }
    return RG_DIALOG_VOID;
}

static void options_handler(rg_gui_option_t *dest)
{
    *dest++ = (rg_gui_option_t){0, _("Music"), "-", RG_DIALOG_FLAG_NORMAL, &music_cb};
    *dest++ = (rg_gui_option_t){0, _("High scores"), NULL, RG_DIALOG_FLAG_NORMAL, &scores_cb};
    *dest++ = (rg_gui_option_t)RG_DIALOG_END;
}

static bool reset_handler(bool hard)
{
    pin_new_game();
    return true;
}

static bool save_state_handler(const char *filename)
{
    return pin_save_state(filename);
}

static bool load_state_handler(const char *filename)
{
    int result = pin_load_state(filename);
    if (result == PIN_LOAD_OTHER)
        rg_gui_alert(_("Load"), _("This save is from another table or firmware version."));
    else if (result == PIN_LOAD_DAMAGED)
        rg_gui_alert(_("Load"), _("The save file is damaged."));
    return result == PIN_LOAD_DONE;
}

static bool screenshot_handler(const char *filename, int width, int height)
{
    return rg_surface_save_image_file(currentUpdate, filename, width, height);
}

void pinball_main(void)
{
    const rg_handlers_t handlers = {
        .loadState = &load_state_handler,
        .saveState = &save_state_handler,
        .reset = &reset_handler,
        .screenshot = &screenshot_handler,
        .event = &event_handler,
        .options = &options_handler,
    };
    app = rg_system_reinit(PIN_SAMPLE_RATE, &handlers, NULL);

    updates[0] = rg_surface_create(PIN_OUT_WIDTH, PIN_OUT_HEIGHT, RG_PIXEL_565_BE, MEM_SLOW);
    updates[1] = rg_surface_create(PIN_OUT_WIDTH, PIN_OUT_HEIGHT, RG_PIXEL_565_BE, MEM_SLOW);
    currentUpdate = updates[0];

    const char *error = pin_init(app->romPath, PIN_SAMPLE_RATE);
    if (error)
        pin_fatal(error);
    // For whoever reads the serial log: which table this is, and what loading it left of the memory
    RG_LOGI("Table: %s", rg_basename(app->romPath));
    RG_LOGI("Memory with the table loaded: %d KB internal, %d KB external free, %d KB external at the lowest",
            (int)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024),
            (int)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024),
            (int)(heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM) / 1024));
    pin_music_enable(rg_settings_get_number(NS_APP, SETTING_MUSIC, 1));
    scores_load();

    if (app->bootFlags & RG_BOOT_RESUME)
        rg_emu_load_state(app->saveSlot);

    rg_system_set_tick_rate(60);
    app->frameskip = 0;

    // Like the emulators: every pass is one 60th of a second of game, and handing over that much sound keeps time
    const float samplesPerFrame = PIN_SAMPLE_RATE / 60.f;
    float sampleDebt = 0;
    int skipFrames = 0;
    bool startWasDown = false;

    while (true)
    {
        const int64_t startTime = rg_system_timer();
        uint32_t joystick = rg_input_read_gamepad();
        bool drawFrame = !skipFrames;
        bool slowFrame = false;

        if (joystick & (RG_KEY_MENU | RG_KEY_OPTION))
        {
            if (joystick & RG_KEY_MENU)
                rg_gui_game_menu();
            else
                rg_gui_options_menu();
            continue;
        }

        uint32_t buttons = 0;
        if (joystick & RG_KEY_LEFT)             buttons |= PIN_KEY_LEFT;
        if (joystick & RG_KEY_A)                buttons |= PIN_KEY_RIGHT;
        if (joystick & (RG_KEY_B | RG_KEY_DOWN)) buttons |= PIN_KEY_PLUNGER;
        if (joystick & RG_KEY_SELECT)           buttons |= PIN_KEY_NUDGE_LEFT;
        if (joystick & RG_KEY_RIGHT)            buttons |= PIN_KEY_NUDGE_RIGHT;
        if (joystick & RG_KEY_UP)               buttons |= PIN_KEY_NUDGE_UP;

        bool startDown = (joystick & RG_KEY_START) != 0;
        if (startDown && !startWasDown)
            pin_start();
        startWasDown = startDown;

        pin_frame(buttons, 1000.f / 60.f);
        if (pin_high_scores_changed())
            scores_save();

        if (drawFrame)
        {
            pin_scale(currentUpdate->data);
            slowFrame = !rg_display_sync(false);
            rg_display_submit(currentUpdate, 0);
            currentUpdate = updates[currentUpdate == updates[0]];
        }

        sampleDebt += samplesPerFrame;
        int count = (int)sampleDebt;
        sampleDebt -= count;
        pin_audio(mono, count);
        for (int i = 0; i < count; i++)
            mixbuffer[i].left = mixbuffer[i].right = mono[i];

        rg_system_tick(rg_system_timer() - startTime);
        rg_audio_submit(mixbuffer, count);

        if (skipFrames == 0)
        {
            int elapsed = rg_system_timer() - startTime;
            if (elapsed > app->frameTime + 1500)
                skipFrames = 1;
            else if (drawFrame && slowFrame)
                skipFrames = 1;
        }
        else if (skipFrames > 0)
        {
            skipFrames--;
        }
    }
}

#else

void pinball_main(void)
{
    rg_gui_alert(_("Pinball"), _("Space Cadet needs an ESP32-S3 with 8 MB of PSRAM."));
    rg_system_exit();
}

#endif
