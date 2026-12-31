#include <rg_system.h>
#include <sys/time.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

#include "applications.h"
#include "bookmarks.h"
#include "browser.h"
#include "gui.h"
#include "music.h"
#include "pictures.h"
#include "radio.h"
#include "store.h"
#include "sysinfo.h"
#include "video.h"
#include "webui.h"
#include "usbdrive.h"
#include "updater.h"
#include <rg_recovery.h>

static rg_app_t *app;

#define SETTING_WEBUI "HTTPFileServer"

static rg_gui_event_t toggle_tab_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    tab_t *tab = gui.tabs[option->arg];
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT || event == RG_DIALOG_ENTER)
    {
        tab->enabled = !tab->enabled;
    }
    strcpy(option->value, tab->enabled ? _("Show") : _("Hide"));
    return RG_DIALOG_VOID;
}

#define TEXT_WIDTH(text) (rg_gui_draw_text(0, 0, 0, (text), 0, 0, RG_TEXT_DUMMY_DRAW).width)

static rg_gui_event_t toggle_tabs_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        rg_gui_option_t options[gui.tabs_count + 1];
        rg_gui_option_t *opt = options;

        for (size_t i = 0; i < gui.tabs_count; ++i)
            *opt++ = (rg_gui_option_t){i, gui.tabs[i]->desc, "...", 1, &toggle_tab_cb};
        *opt++ = (rg_gui_option_t)RG_DIALOG_END;

        // The user's font, or a narrower one if a system's full name wouldn't fit beside its value
        const int fonts[] = {-1, 5, 3}; // Vera 11, DejaVu 12
        int user_font = -1;
        for (size_t f = 0; f < RG_COUNT(fonts); ++f)
        {
            const int previous = rg_gui_use_font(fonts[f]);
            if (f == 0)
                user_font = previous;
            int names = 0;
            for (size_t i = 0; i < gui.tabs_count; ++i)
                names = RG_MAX(names, TEXT_WIDTH(gui.tabs[i]->desc));
            if (names + TEXT_WIDTH(": ") + RG_MAX(TEXT_WIDTH(_("Show")), TEXT_WIDTH(_("Hide"))) <= gui.width * 82 / 100 - 28)
                break;
        }
        rg_gui_dialog(option->label, options, 0);
        rg_gui_use_font(user_font);
    }
    return RG_DIALOG_VOID;
}

static rg_gui_event_t scroll_mode_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    const char *modes[SCROLL_MODE_COUNT] = {_("Center"), _("Paging")};
    const int max = SCROLL_MODE_COUNT - 1;

    if (event == RG_DIALOG_PREV && --gui.scroll_mode < 0)
        gui.scroll_mode = max;
    if (event == RG_DIALOG_NEXT && ++gui.scroll_mode > max)
        gui.scroll_mode = 0;

    gui.scroll_mode %= SCROLL_MODE_COUNT;

    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
        return RG_DIALOG_REDRAW;

    strcpy(option->value, modes[gui.scroll_mode]);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t screensaver_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    static const int steps[] = {0, 1, 2, 5, 10};
    int i = 0;
    while (i < 4 && steps[i] < gui.screensaver)
        i++;
    if (event == RG_DIALOG_PREV)
        i = (i + 4) % 5;
    if (event == RG_DIALOG_NEXT)
        i = (i + 1) % 5;
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        gui.screensaver = steps[i];
        gui_save_config();
    }
    if (gui.screensaver)
        sprintf(option->value, "%d min", gui.screensaver);
    else
        strcpy(option->value, _("Off"));
    return RG_DIALOG_VOID;
}

#ifdef RG_PROJECT_NAME_SUFFIX
static rg_gui_event_t boot_screen_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    const int step = event == RG_DIALOG_PREV ? -BOOT_SCREEN_STEP : event == RG_DIALOG_NEXT ? BOOT_SCREEN_STEP : 0;
    if (step)
    {
        gui.boot_screen = RG_MAX(RG_MIN(gui.boot_screen + step, BOOT_SCREEN_MAX), 0);
        gui_save_config();
    }
    if (gui.boot_screen)
        sprintf(option->value, "%d.%d s", gui.boot_screen / 1000, gui.boot_screen % 1000 / 100);
    else
        strcpy(option->value, _("Off"));
    return RG_DIALOG_VOID;
}
#endif

static rg_gui_event_t start_screen_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    const char *modes[START_SCREEN_COUNT] = {_("Auto"), _("Carousel"), _("Browser")};
    const int max = START_SCREEN_COUNT - 1;

    if (event == RG_DIALOG_PREV && --gui.start_screen < 0)
        gui.start_screen = max;
    if (event == RG_DIALOG_NEXT && ++gui.start_screen > max)
        gui.start_screen = 0;

    gui.start_screen %= START_SCREEN_COUNT;

    strcpy(option->value, modes[gui.start_screen]);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t show_preview_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    const char *modes[] = {_("None"), _("Cover,Save"), _("Save,Cover"), _("Cover only"), _("Save only")};
    const int max = PREVIEW_MODE_COUNT - 1;

    if (event == RG_DIALOG_PREV && --gui.show_preview < 0)
        gui.show_preview = max;
    if (event == RG_DIALOG_NEXT && ++gui.show_preview > max)
        gui.show_preview = 0;

    gui.show_preview %= PREVIEW_MODE_COUNT;

    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        gui_set_preview(gui_get_current_tab(), NULL);
        if (gui.browse)
        {
            // Ugly hack otherwise gui_load_preview will abort...
            rg_input_wait_for_key(RG_KEY_ALL, false, 1000);
            gui.joystick = 0;
            gui_load_preview(gui_get_current_tab());
        }
        return RG_DIALOG_REDRAW;
    }

    strcpy(option->value, modes[gui.show_preview]);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t color_theme_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int max = RG_COUNT(gui.themes) - 1;

    if (event == RG_DIALOG_PREV && --gui.color_theme < 0)
        gui.color_theme = max;
    if (event == RG_DIALOG_NEXT && ++gui.color_theme > max)
        gui.color_theme = 0;

    gui.color_theme %= RG_COUNT(gui.themes);
    gui.theme = &gui.themes[gui.color_theme];

    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
        return RG_DIALOG_REDRAW;

    sprintf(option->value, "%d/%d", gui.color_theme + 1, max + 1);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t startup_app_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    const char *modes[] = {_("Last game"), _("Launcher")};
    int max = 1;

    if (event == RG_DIALOG_PREV && --gui.startup_mode < 0)
        gui.startup_mode = max;
    if (event == RG_DIALOG_NEXT && ++gui.startup_mode > max)
        gui.startup_mode = 0;

    strcpy(option->value, modes[gui.startup_mode % (max + 1)]);
    return RG_DIALOG_VOID;
}

#ifdef RG_ENABLE_NETWORKING
static rg_gui_event_t updater_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        updater_show_dialog();
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}

static rg_gui_event_t webui_switch_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    bool enabled = rg_settings_get_number(NS_APP, SETTING_WEBUI, 0);
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT || event == RG_DIALOG_ENTER)
    {
        enabled = !enabled;
        webui_stop();
        if (enabled)
            webui_start();
        rg_settings_set_number(NS_APP, SETTING_WEBUI, enabled);
    }
    strcpy(option->value, enabled ? _("On") : _("Off"));
    return RG_DIALOG_VOID;
}
#endif

static rg_gui_event_t prebuild_cache_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
        #ifdef RG_ENABLE_NETWORKING
        webui_stop();
        #endif
        crc_cache_prebuild();
    }
    return RG_DIALOG_VOID;
}

static rg_gui_event_t usbdrive_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
        usbdrive_run();
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}

// Bench menu: speed trials for the screen and the card, with a measurement. See docs/lafvin/bench-sheet.md.
#if defined(RG_SCREEN_SPEED_SELECTABLE) || defined(RG_STORAGE_SDMMC_TRIAL)
static rg_gui_event_t bench_screen_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    int mhz = rg_display_get_bus_speed(NULL);
    if (event == RG_DIALOG_ENTER)
    {
        int next = mhz == 40 ? 80 : 40;
        char message[160];
        snprintf(message, sizeof(message), "Start again with the screen at %d MHz?\nIf the picture is wrong, switch the board off and on: it comes back at %d.", next, mhz);
        if (rg_gui_confirm("Screen speed", message, false))
        {
            if (next == 40)
                rg_display_set_bus_speed(40, false);
            else
                rg_display_set_bus_speed(next, true);
            rg_system_restart();
        }
        return RG_DIALOG_REDRAW;
    }
    sprintf(option->value, "%d MHz", mhz);
    return RG_DIALOG_VOID;
}

static rg_gui_event_t bench_card_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    static const char *names[] = {"SPI 20 MHz", "SD 1-bit 20 MHz", "SD 1-bit 40 MHz"};
    int mode = rg_storage_get_card_mode(NULL);
    if (event == RG_DIALOG_ENTER)
    {
        const rg_gui_option_t options[] = {
            {0, names[0], NULL, RG_DIALOG_FLAG_NORMAL, NULL},
            {1, names[1], NULL, RG_DIALOG_FLAG_NORMAL, NULL},
            {2, names[2], NULL, RG_DIALOG_FLAG_NORMAL, NULL},
            RG_DIALOG_END,
        };
        intptr_t sel = rg_gui_dialog("Card mode", options, mode);
        if (sel < 0 || sel > 2 || sel == mode)
            return RG_DIALOG_REDRAW;
        // A card that runs on SPI doesn't go back to SD mode before its power is cut (ESP-IDF, "Sharing the SPI Bus
        // Among SD Cards and Other SPI Devices"), so after a mere restart it can never answer in SD mode.
        const bool power_cut = mode == 0;
        if (power_cut && !rg_gui_confirm("Card mode", "The card must lose its power once to try this.\n\n"
                "The console shuts down now. Then unplug both USB cables, wait 5 seconds and plug in again. "
                "RESET is not enough.\n\nShut down now?", true))
            return RG_DIALOG_REDRAW;
        if (rg_storage_set_card_mode(sel))
        {
            gui_save_config();
            rg_settings_commit();
            if (power_cut)
                rg_system_shutdown_message("Now unplug both USB cables,\nwait 5 seconds and plug in again.\n\nThe card is then tried in SD mode.");
            rg_system_restart();
        }
        return RG_DIALOG_REDRAW;
    }
    strcpy(option->value, names[mode]);
    return RG_DIALOG_VOID;
}

// Every block of the test file is different and depends on its place in the file, so that a block that came back from the
// wrong place counts as an error too (the idea of the card testers f3 and H2testw).
static uint32_t bench_word(uint32_t place)
{
    uint32_t x = place * 2654435761u + 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    return x ^ x << 5;
}

static rg_gui_event_t bench_run_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        // Screen: 20 full-screen fills, timed until the last one has left the SPI bus
        int64_t start = rg_system_timer();
        for (int i = 0; i < 20; i++)
            rg_display_clear(i & 1 ? C_NAVY : C_DARK_GREEN);
        rg_display_sync(true);
        int frame_us = (rg_system_timer() - start) / 20;

        // Card: 2 MB written to a scratch file, then read back and compared, then removed. Only the card's share is timed.
        const char *path = RG_BASE_PATH_CACHE "/speedtest.tmp";
        const size_t block = 32768, blocks = 64, words = block / 4;
        int write_kbs = 0, read_kbs = 0, wrong = 0; // wrong: blocks that didn't come back as written
        uint32_t *buffer = malloc(block);
        rg_gui_draw_message("Testing the card...");
        if (buffer && rg_storage_ready())
        {
            FILE *fp = fopen(path, "wb");
            if (fp)
            {
                int64_t spent = 0;
                size_t done = 0;
                bool good = true;
                while (good && done < blocks)
                {
                    for (size_t i = 0; i < words; i++)
                        buffer[i] = bench_word(done * words + i);
                    start = rg_system_timer();
                    good = fwrite(buffer, block, 1, fp) == 1;
                    spent += rg_system_timer() - start;
                    done += good;
                }
                start = rg_system_timer();
                good = fclose(fp) == 0 && good;
                spent += rg_system_timer() - start;
                if (good)
                    write_kbs = (int)((int64_t)block * blocks * 1000 / (spent + 1));
            }
            fp = write_kbs ? fopen(path, "rb") : NULL;
            if (fp)
            {
                int64_t spent = 0;
                size_t done = 0;
                while (done < blocks)
                {
                    start = rg_system_timer();
                    const bool good = fread(buffer, block, 1, fp) == 1;
                    spent += rg_system_timer() - start;
                    if (!good)
                        break;
                    size_t i = 0;
                    while (i < words && buffer[i] == bench_word(done * words + i))
                        i++;
                    wrong += i < words;
                    done++;
                }
                fclose(fp);
                if (done == blocks)
                    read_kbs = (int)((int64_t)block * blocks * 1000 / (spent + 1));
            }
            remove(path);
        }
        free(buffer);
        gui_redraw();
        char message[240];
        const char *verdict = !write_kbs ? "The card could not be written." : !read_kbs ? "The card could not be read back."
                              : wrong ? "The card gave back WRONG DATA.\nDon't use this mode." : "All data came back right.";
        RG_LOGW("Speed test: screen %d MHz %d us a frame, card mode %d write %d KB/s read %d KB/s, %d of %d blocks wrong. %s\n",
                rg_display_get_bus_speed(NULL), frame_us, rg_storage_get_card_mode(NULL), write_kbs, read_kbs, wrong, (int)blocks, verdict);
        snprintf(message, sizeof(message), "Screen at %d MHz:\n%d.%d ms a full frame (%d a second)\n\nCard, mode %d:\nwrite %d KB/s, read %d KB/s\n%s",
                 rg_display_get_bus_speed(NULL), frame_us / 1000, (frame_us % 1000) / 100, frame_us ? 1000000 / frame_us : 0,
                 rg_storage_get_card_mode(NULL), write_kbs, read_kbs, verdict);
        rg_gui_alert("Speed test", message);
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}

static rg_gui_event_t bench_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        const rg_gui_option_t options[] = {
            {0, "Screen speed",   "-",  RG_DIALOG_FLAG_NORMAL, &bench_screen_cb},
            {0, "Card mode",      "-",  RG_DIALOG_FLAG_NORMAL, &bench_card_cb},
            {0, "Run speed test", NULL, RG_DIALOG_FLAG_NORMAL, &bench_run_cb},
            RG_DIALOG_END,
        };
        rg_gui_dialog(option->label, options, 0);
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}

// Called once at start: asks whether a trial speed should be kept, and reports a failed card trial
static void bench_check_trials(void)
{
    bool trial = false, failed = false;
    int mhz = rg_display_get_bus_speed(&trial);
    rg_storage_get_card_mode(&failed);
    if (trial)
    {
        char message[120];
        snprintf(message, sizeof(message), "The screen is running at %d MHz.\nKeep this speed?", mhz);
        if (rg_gui_confirm("Screen speed", message, false))
            rg_display_set_bus_speed(mhz, false);
        else
            rg_system_restart();
    }
    if (failed)
        rg_gui_alert("Card mode", "The card did not answer in SD mode, so it is back on SPI.\n\nIf games are missing, unplug both USB cables and plug in again.");
}
#endif

static rg_gui_event_t install_update_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
        updater_pick_image();
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}

static rg_gui_event_t usbpad_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
        usbpad_run();
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}

#ifdef RG_SLEEP_WAKE_GPIO
static rg_gui_event_t sleep_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
        if (rg_gui_confirm(_("Sleep"), "The console sleeps until you press MENU.\n\nSleep now?", true))
        {
            rg_settings_commit();
            rg_system_sleep();
        }
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}
#endif

static rg_gui_event_t shutdown_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
        if (rg_gui_confirm("Shut down", "Saves settings and releases the card. Only RESET or power starts the console again.\n\nShut down now?", true))
        {
            gui_save_config();
            rg_system_shutdown();
        }
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}

static rg_gui_event_t restart_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
        if (rg_gui_confirm("Restart", "Restart the console now?", true))
        {
            gui_save_config();
            rg_settings_commit();
            rg_system_restart();
        }
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}

static rg_gui_event_t settings_backup_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event != RG_DIALOG_ENTER)
        return RG_DIALOG_VOID;
    rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
    gui_save_config();
    rg_recovery_backup_settings();
    return RG_DIALOG_REDRAW;
}

static rg_gui_event_t settings_restore_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event != RG_DIALOG_ENTER)
        return RG_DIALOG_VOID;
    rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
    gui_save_config();
    rg_recovery_restore_settings();
    return RG_DIALOG_REDRAW;
}

// A on the System page. Every row is a setting or an action that also has its place in the other menus.
static void system_controls(void)
{
    rg_gui_option_t options[20];
    int count = rg_gui_get_quick_options(options, 10);
#if defined(RG_SCREEN_SPEED_SELECTABLE) || defined(RG_STORAGE_SDMMC_TRIAL)
    options[count++] = (rg_gui_option_t){0, "Screen speed", "-", RG_DIALOG_FLAG_NORMAL, &bench_screen_cb};
    options[count++] = (rg_gui_option_t){0, "Run speed test", NULL, RG_DIALOG_FLAG_NORMAL, &bench_run_cb};
#endif
    options[count++] = (rg_gui_option_t)RG_DIALOG_SEPARATOR;
#ifdef RG_SLEEP_WAKE_GPIO
    options[count++] = (rg_gui_option_t){0, _("Sleep"), NULL, RG_DIALOG_FLAG_NORMAL, &sleep_cb};
#endif
    options[count++] = (rg_gui_option_t){0, "Back up settings", NULL, RG_DIALOG_FLAG_NORMAL, &settings_backup_cb};
    options[count++] = (rg_gui_option_t){0, "Restore settings", NULL, RG_DIALOG_FLAG_NORMAL, &settings_restore_cb};
    options[count++] = (rg_gui_option_t){0, "Restart", NULL, RG_DIALOG_FLAG_NORMAL, &restart_cb};
    options[count++] = (rg_gui_option_t){0, "Shut down", NULL, RG_DIALOG_FLAG_NORMAL, &shutdown_cb};
    options[count] = (rg_gui_option_t)RG_DIALOG_END;
    rg_gui_dialog("Controls", options, 0);
    gui_update_theme();
    rg_settings_commit();
}

static rg_gui_event_t system_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        rg_input_wait_for_key(RG_KEY_ANY, false, 1000);
        sysinfo_run(&system_controls);
        return RG_DIALOG_REDRAW;
    }
    return RG_DIALOG_VOID;
}

static void retro_loop(void)
{
    tab_t *tab = NULL;
    int64_t next_repeat = 0;
    int64_t next_idle_event = 0;
    int repeats = 0;
    int joystick, prev_joystick;
    int change_tab = 0;
    int open_tab = -1; // like change_tab, but for a chosen tab
    int browse_last = -1;
    bool redraw_pending = true;
    uint32_t still_held = 0;

    gui_init(app->isColdBoot);
#ifdef RG_PROJECT_NAME_SUFFIX // it shows that name
    if (app->isPowerOn && rg_storage_ready())
        gui_boot_screen();
#endif
    store_init();
    applications_init();
    bookmarks_init();
    music_init();
    radio_init();
    video_init();
    pictures_init();
    // browser_init();
    gui_sort_tabs(app->isPowerOn && !gui.browse);

#ifdef RG_ENABLE_NETWORKING
    rg_network_init();
    if (rg_settings_get_number(NS_APP, SETTING_WEBUI, true))
        webui_start();
#endif

    if (!gui_get_current_tab())
        gui.selected_tab = 0;
    tab = gui_set_current_tab(gui.selected_tab);

    // A button held since before the start, from leaving a game or an app, does nothing until it is let go
    still_held = rg_input_read_gamepad();

    while (true)
    {
        // At the moment the HTTP server has absolute priority because it may change UI elements.
        // It's also risky to let the user do file accesses at the same time (thread safety, SPI, etc)...
        if (gui.http_lock)
        {
            rg_gui_draw_message(_("HTTP Server Busy..."));
            redraw_pending = true;
            rg_task_delay(100);
            continue;
        }

        prev_joystick = gui.joystick;
        joystick = 0;

        gui.joystick = rg_input_read_gamepad();
        still_held &= gui.joystick;
        gui.joystick &= ~still_held;

        if (gui.joystick)
        {
            if (prev_joystick != gui.joystick)
            {
                joystick = gui.joystick;
                repeats = 0;
                next_repeat = rg_system_timer() + 400000;
            }
            else if ((rg_system_timer() - next_repeat) >= 0)
            {
                joystick = gui.joystick;
                repeats++;
                next_repeat = rg_system_timer() + 400000 / (repeats + 1);
            }
        }

        if (joystick & (RG_KEY_MENU|RG_KEY_OPTION))
        {
            if (joystick == RG_KEY_MENU)
                rg_gui_about_menu();
            else
                rg_gui_options_menu();

            gui_update_theme();
            gui_save_config();
            rg_settings_commit();
            redraw_pending = true;
        }

        int64_t start_time = rg_system_timer();

        if (!tab->enabled && !change_tab)
        {
            change_tab = 1;
        }

        if (change_tab || open_tab >= 0 || gui.browse != browse_last)
        {
            if (open_tab >= 0)
            {
                gui_event(TAB_LEAVE, tab);
                tab = gui_set_current_tab(open_tab);
                open_tab = -1;
            }
            if (change_tab)
            {
                gui_event(TAB_LEAVE, tab);
                tab = gui_set_current_tab(gui.selected_tab + change_tab);
                for (int tabs = gui.tabs_count; !tab->enabled && --tabs > 0;)
                    tab = gui_set_current_tab(gui.selected_tab + change_tab);
                change_tab = 0;
            }

            if (gui.browse)
            {
                if (!tab->initialized)
                {
                    gui_redraw();
                    gui_init_tab(tab);
                }
                gui_event(TAB_ENTER, tab);
            }

            browse_last = gui.browse;
            redraw_pending = true;
        }

        if (gui.browse)
        {
            if (joystick == RG_KEY_SELECT) {
                change_tab = -1;
            }
            else if (joystick == RG_KEY_START) {
                change_tab = 1;
            }
            else if (joystick == RG_KEY_UP) {
                gui_scroll_list(tab, SCROLL_LINE, -1);
                redraw_pending = true;
            }
            else if (joystick == RG_KEY_DOWN) {
                gui_scroll_list(tab, SCROLL_LINE, 1);
                redraw_pending = true;
            }
            else if (joystick == RG_KEY_LEFT) {
                gui_scroll_list(tab, SCROLL_PAGE, -1);
                redraw_pending = true;
            }
            else if (joystick == RG_KEY_RIGHT) {
                gui_scroll_list(tab, SCROLL_PAGE, 1);
                redraw_pending = true;
            }
            else if (joystick == RG_KEY_A) {
                gui_event(TAB_ACTION, tab);
                redraw_pending = true;
            }
            else if (joystick == RG_KEY_B) {
                if (tab->navpath)
                    gui_event(TAB_BACK, tab);
                else
                {
                    gui.browse = false;
                    gui.pick_system = true;
                }
                redraw_pending = true;
            }
        }
        else
        {
            const bool classic = gui.layout == LAYOUT_CLASSIC;

            if (joystick & (RG_KEY_UP|RG_KEY_DOWN)) {
                const int step = (joystick & RG_KEY_UP) ? -1 : 1;
                open_tab = gui_find_tab(gui.selected_tab, step, classic || !gui.pick_system);
            }
            else if (joystick & (RG_KEY_SELECT|RG_KEY_START)) {
                change_tab = (joystick & RG_KEY_SELECT) ? -1 : 1;
            }
            else if (classic && (joystick & (RG_KEY_LEFT|RG_KEY_RIGHT))) {
                change_tab = (joystick & RG_KEY_LEFT) ? -1 : 1;
            }
            else if (joystick == RG_KEY_A || (joystick == RG_KEY_RIGHT && gui_find_tab(gui.selected_tab, 1, false) == gui.selected_tab)) {
                // A group of one opens at once
                if (classic || gui.pick_system || gui_find_tab(gui.selected_tab, 1, false) == gui.selected_tab)
                    gui.browse = true;
                else
                    gui.pick_system = redraw_pending = true;
            }
            else if (joystick == RG_KEY_RIGHT) {
                gui.pick_system = redraw_pending = true;
            }
            else if (joystick & (RG_KEY_LEFT|RG_KEY_B)) {
                gui.pick_system = false;
                redraw_pending = true;
            }
        }

        if (redraw_pending)
        {
            redraw_pending = false;
            gui_redraw();
        }

        rg_system_tick(rg_system_timer() - start_time);

        if ((gui.joystick|joystick) & RG_KEY_ANY)
        {
            gui.idle_counter = 0;
            next_idle_event = rg_system_timer() + 100000;
        }
        else if (rg_system_timer() >= next_idle_event)
        {
            gui.idle_counter++;
            gui.joystick = 0;
            prev_joystick = 0;
            gui_event(TAB_IDLE, tab);
            next_idle_event = rg_system_timer() + 100000;
            if (gui.idle_counter % 10 == 1)
                redraw_pending = true;
            if (gui.screensaver && gui.idle_counter >= (uint32_t)gui.screensaver * 600)
            {
                gui_screensaver(); // returns on a key press, which is swallowed
                joystick = prev_joystick = 0;
                redraw_pending = true;
            }
        }
        else if (gui.idle_counter)
        {
            rg_task_delay(10);
        }
    }
}

static void try_migrate(void)
{
    // A handful of retro-go versions used the weird /odroid/*.txt to store books. Let's move them!
    if (rg_settings_get_number(NS_GLOBAL, "Migration", 0) < 1290)
    {
    #ifdef RG_TARGET_ODROID_GO
        rg_storage_mkdir(RG_BASE_PATH_CONFIG);
        rename(RG_STORAGE_ROOT "/odroid/favorite.txt", RG_BASE_PATH_CONFIG "/favorite.txt");
        rename(RG_STORAGE_ROOT "/odroid/recent.txt", RG_BASE_PATH_CONFIG "/recent.txt");
    #endif
        rg_settings_set_number(NS_GLOBAL, "Migration", 1290);
        rg_settings_commit();
    }

    // Some of our save formats have diverged and cause issue when they're shared with Go-Play
    if (rg_settings_get_number(NS_GLOBAL, "Migration", 0) < 1390)
    {
    #ifdef RG_TARGET_ODROID_GO
        if (rg_storage_exists(RG_STORAGE_ROOT "/odroid/data"))
            rg_gui_alert("Save path changed in 1.32",
                "Save format is no longer fully compatible with Go-Play and can cause corruption.\n\n"
                "Please copy the contents of:\n /odroid/data\nto\n /retro-go/saves.");
    #endif
        rg_settings_set_number(NS_GLOBAL, "Migration", 1390);
        rg_settings_commit();
    }

    if (rg_settings_get_number(NS_GLOBAL, "Migration", 0) < 1440)
    {
        // Bit order and default value of the indicators has changed in 1.44, reset it
        rg_settings_set_number(NS_GLOBAL, "Indicators", (1 << RG_INDICATOR_POWER_LOW));
        rg_settings_set_number(NS_GLOBAL, "Migration", 1440);
        rg_settings_commit();
    }
}

void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW)
        gui_redraw();
}

static void options_handler(rg_gui_option_t *dest)
{
    const rg_gui_option_t options[] = {
        {0, _("Color theme"),  "-", RG_DIALOG_FLAG_NORMAL, &color_theme_cb},
        {0, _("Preview"),      "-", RG_DIALOG_FLAG_NORMAL, &show_preview_cb},
        {0, _("Scroll mode"),  "-", RG_DIALOG_FLAG_NORMAL, &scroll_mode_cb},
        {0, "Screen saver",    "-", RG_DIALOG_FLAG_NORMAL, &screensaver_cb},
        {0, "Slideshow",       "-", strcmp(gui_get_current_tab()->name, "pictures") == 0 ? RG_DIALOG_FLAG_NORMAL : RG_DIALOG_FLAG_HIDDEN, &pictures_slideshow_cb},
        #ifdef RG_PROJECT_NAME_SUFFIX
        {0, "Boot screen",     "-", RG_DIALOG_FLAG_NORMAL, &boot_screen_cb},
        #endif
        {0, _("Start screen"), "-", RG_DIALOG_FLAG_NORMAL, &start_screen_cb},
        {0, _("Hide tabs"),    "-", RG_DIALOG_FLAG_NORMAL, &toggle_tabs_cb},
        #ifdef RG_ENABLE_NETWORKING
        {0, _("File server"),  "-", RG_DIALOG_FLAG_NORMAL, &webui_switch_cb},
        #endif
        {0, _("Startup app"),  "-", RG_DIALOG_FLAG_NORMAL, &startup_app_cb},
        RG_DIALOG_END,
    };
    memcpy(dest, options, sizeof(options));
}

// The rows of MENU, in the order people need them. Debug menu, About and Reset settings follow in rg_gui_about_menu().
static void about_handler(rg_gui_option_t *dest)
{
    #ifdef RG_SLEEP_WAKE_GPIO
    *dest++ = (rg_gui_option_t){0, _("Sleep"), NULL, RG_DIALOG_FLAG_NORMAL, &sleep_cb};
    #endif
    *dest++ = (rg_gui_option_t){0, "Shut down", NULL, RG_DIALOG_FLAG_NORMAL, &shutdown_cb};
    if (usbdrive_available())
        *dest++ = (rg_gui_option_t){0, _("USB drive mode"), NULL, RG_DIALOG_FLAG_NORMAL, &usbdrive_cb};
    if (usbpad_available())
        *dest++ = (rg_gui_option_t){0, _("USB gamepad"), NULL, RG_DIALOG_FLAG_NORMAL, &usbpad_cb};
    *dest++ = (rg_gui_option_t){0, "System", NULL, RG_DIALOG_FLAG_NORMAL, &system_cb};
    #if defined(RG_ENABLE_NETWORKING) && RG_UPDATER_ENABLE
    *dest++ = (rg_gui_option_t){0, _("Check for updates"), NULL, RG_DIALOG_FLAG_NORMAL, &updater_cb};
    #endif
    if (updater_can_install())
        *dest++ = (rg_gui_option_t){0, _("Install update from card"), NULL, RG_DIALOG_FLAG_NORMAL, &install_update_cb};
    *dest++ = (rg_gui_option_t){0, _("Build CRC cache"), NULL, RG_DIALOG_FLAG_NORMAL, &prebuild_cache_cb};
#if defined(RG_SCREEN_SPEED_SELECTABLE) || defined(RG_STORAGE_SDMMC_TRIAL)
    *dest++ = (rg_gui_option_t){0, "Bench", NULL, RG_DIALOG_FLAG_NORMAL, &bench_cb};
#endif
    *dest++ = (rg_gui_option_t)RG_DIALOG_END;
}

void app_main(void)
{
    const rg_handlers_t handlers = {
        .event = &event_handler,
        .options = &options_handler,
        .about = &about_handler,
    };

    app = rg_system_init(32000, &handlers, NULL);
    app->configNs = "launcher";
    app->isLauncher = true;

    if (!rg_storage_ready())
    {
        rg_display_clear(C_SKY_BLUE);
        rg_gui_alert(_("SD Card Error"), _("Storage mount failed.\nMake sure the card is FAT32."));
    }
    else
    {
        rg_storage_mkdir(RG_BASE_PATH_CACHE);
        rg_storage_mkdir(RG_BASE_PATH_CONFIG);
        try_migrate();
    }

#if defined(RG_SCREEN_SPEED_SELECTABLE) || defined(RG_STORAGE_SDMMC_TRIAL)
    bench_check_trials();
#endif

#ifdef ESP_PLATFORM
    // The launcher makes a lot of small allocations and it sometimes fills internal RAM, causing the SD Card driver to
    // stop working. Lowering CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL and manually using rg_alloc to do internal allocs when
    // needed is a better solution, but that would have to be done for every app. This is a good workaround for now.
    heap_caps_malloc_extmem_enable(1024);
#endif

    retro_loop();
}
