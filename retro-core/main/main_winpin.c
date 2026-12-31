// Ultimate Pinball (Wildfire Studios, 2003) on the kit: the table's own Windows program runs unchanged on the x86
// interpreter in retro-core/components/winpin. The table's files are read from the folder of the EXE picked in
// the launcher (roms/upb/SPACERAN.EXE with SPACERAN.BNK and SR_G640.BNK). Guide: docs/lafvin/ultimate-pinball.md.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0.
#include "shared.h"

#if defined(CONFIG_IDF_TARGET_ESP32S3)

#include <winpin.h>
#include <stdlib.h>
#include <string.h>

#define UPB_WIDTH 320
#define UPB_HEIGHT 240
#define UPB_ADDRESS_SPACE (20 << 20)   // the table's own memory: most of it lives in the swap file on the card
#define UPB_ADDRESS_BIG (24 << 20)     // the same for a table in 800x600: World War uses 22.9 MB
#define UPB_POOL (2 << 20)             // of the memory kept, this much holds packed pages
#define UPB_RESIDENT_MOST (7 << 20)    // how much of it is kept in the kit's memory at most: every page kept saves trips to the card
#define UPB_RESIDENT_LEAST (2 << 20)
#define UPB_LEFT_FREE (2 << 20)        // memory for a screenshot, which takes up to 1.7 MB for a moment. In between the table has it,
#define UPB_LEFT_ALWAYS (700 << 10)    // but for this much, for the menus
#define UPB_PIECE 25000                // instructions between looks at the buttons: about 50 ms on the kit
#define UPB_LOADING_AFTER 500000       // microseconds without a new picture before it counts as loading
#define UPB_SLOW_FPS 30                // pictures a second when the kit can't keep up with WINPIN_FPS; the game keeps its speed
#define UPB_SWAP_FILE RG_BASE_PATH_CACHE "/winpin.swp"

static rg_app_t *app;
static rg_surface_t *updates[2];
static rg_surface_t *currentUpdate; // being drawn
static rg_surface_t *shownUpdate;   // the last one that went to the screen
static rg_audio_sample_t mixbuffer[WINPIN_RATE / UPB_SLOW_FPS + 8];
static char settingsFile[RG_PATH_MAX];
static uint32_t settingsSaved, settingsWait;

// The kit's buttons and the keys the tables read (DirectInput scan codes)
static const struct { uint32_t button; int key; } keymap[] = {
    {RG_KEY_LEFT, 0x2A},   // left Shift: left flipper
    {RG_KEY_A, 0x36},      // right Shift: right flipper
    {RG_KEY_B, 0x1C},      // Enter: plunger
    {RG_KEY_DOWN, 0x1C},
    {RG_KEY_START, 0x02},  // "1": one player
    {RG_KEY_SELECT, 0x2C}, // Z: nudge from the left
    {RG_KEY_RIGHT, 0x35},  // /: nudge from the right
    {RG_KEY_UP, 0x39},     // space: nudge up
};

// Picks the pictures a second by how long the last second's took: 30 after two seconds over the time there is, 60
// again after five in which even twice the work of a picture would have fitted
static int pick_fps(int fps, int busy)
{
    static int total, pictures, slow, fast;
    total += busy;
    if (++pictures < fps)
        return fps;
    int average = total / pictures;
    total = pictures = 0;
    slow = fps == WINPIN_FPS && average > 1000000 / WINPIN_FPS ? slow + 1 : 0;
    fast = fps != WINPIN_FPS && average < 1000000 / WINPIN_FPS * 4 / 5 ? fast + 1 : 0;
    if (slow < 2 && fast < 5)
        return fps;
    fps = slow ? UPB_SLOW_FPS : WINPIN_FPS;
    slow = fast = 0;
    if (!winpin_rate(fps))
        return WINPIN_FPS;
    RG_LOGI("A picture took %d us: %d pictures a second from now on", average, fps);
    rg_system_set_tick_rate(fps);
    return fps;
}

// One line in the log every ten seconds of play: where the time goes, for the bench sheet
static void note_time(int busy, int whole, bool drawn)
{
    static int pictures, shown, most;
    static int64_t busySum, wholeSum;
    pictures++;
    shown += drawn;
    busySum += busy;
    wholeSum += whole;
    most = RG_MAX(most, busy);
    if (wholeSum < 10000000)
        return;
    static winpin_stats_t before;
    winpin_stats_t s = winpin_stats();
    RG_LOGI("%d pictures in %d ms, %d shown; work %d us each, %d at most; wait for the sound %d us; pages: %d read, %d written, %d unpacked", pictures,
            (int)(wholeSum / 1000), shown, (int)(busySum / pictures), most, (int)((wholeSum - busySum) / pictures),
            (int)(s.page_reads - before.page_reads), (int)(s.page_writes - before.page_writes), (int)(s.unpacks - before.unpacks));
    before = s;
    pictures = shown = most = 0;
    busySum = wholeSum = 0;
}

static void fatal(const char *message)
{
    rg_gui_alert(_("Ultimate Pinball"), message);
    rg_system_exit();
}

static void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW)
        rg_display_submit(shownUpdate, 0);
    // Every ordinary way out comes through here before the card is released: Quit, MENU while loading, sleep, shut down
    if (event == RG_EVENT_SHUTDOWN)
    {
        if (winpin_settings_serial() != settingsSaved)
            winpin_settings_save(settingsFile);
        winpin_close();
    }
}

static bool screenshot_handler(const char *filename, int width, int height)
{
    winpin_lend(true);
    bool saved = rg_surface_save_image_file(shownUpdate, filename, width, height);
    winpin_lend(false);
    return saved;
}

// Figures for the bench sheet: how much of the table is in memory and how often the card was needed
static rg_gui_event_t memory_cb(rg_gui_option_t *opt, rg_gui_event_t event)
{
    winpin_stats_t s = winpin_stats();
    snprintf(opt->value, 32, "%d of %d KB", (int)(s.kept >> 10), (int)(s.heap_peak >> 10));
    return RG_DIALOG_VOID;
}

static rg_gui_event_t swap_cb(rg_gui_option_t *opt, rg_gui_event_t event)
{
    winpin_stats_t s = winpin_stats();
    snprintf(opt->value, 32, "%d in, %d out", (int)s.page_reads, (int)s.page_writes);
    return RG_DIALOG_VOID;
}

static void options_handler(rg_gui_option_t *dest)
{
    *dest++ = (rg_gui_option_t){0, _("Memory"), "-", RG_DIALOG_FLAG_NORMAL, &memory_cb};
    *dest++ = (rg_gui_option_t){0, _("Card pages"), "-", RG_DIALOG_FLAG_NORMAL, &swap_cb};
    *dest++ = (rg_gui_option_t)RG_DIALOG_END;
}

void winpin_main(void)
{
    const rg_handlers_t handlers = {
        .screenshot = &screenshot_handler,
        .event = &event_handler,
        .options = &options_handler,
    };
    app = rg_system_reinit(WINPIN_RATE, &handlers, NULL);

    char folder[RG_PATH_MAX];
    snprintf(folder, sizeof folder, "%s", app->romPath);
    char *slash = strrchr(folder, '/');
    if (!slash)
        fatal(_("No table picked."));
    *slash = 0;

    // Read before the two pictures are made and take them off by hand: the figure is up to a second old
    int spare = (int)rg_system_get_stats().freeBlockExt - 2 * UPB_WIDTH * UPB_HEIGHT * 2 - UPB_LEFT_FREE;
    updates[0] = rg_surface_create(UPB_WIDTH, UPB_HEIGHT, RG_PIXEL_565_BE, MEM_SLOW);
    updates[1] = rg_surface_create(UPB_WIDTH, UPB_HEIGHT, RG_PIXEL_565_BE, MEM_SLOW);
    currentUpdate = updates[0];
    shownUpdate = updates[1];
    memset(shownUpdate->data, 0, UPB_WIDTH * UPB_HEIGHT * 2);
    memset(currentUpdate->data, 0, UPB_WIDTH * UPB_HEIGHT * 2);
    rg_audio_set_largest_submit(RG_COUNT(mixbuffer));

    // Keep as much of the table in memory as the kit can spare; the rest waits in a file on the card
    if (spare < UPB_RESIDENT_LEAST)
        fatal(_("Not enough memory for a table."));
    uint32_t resident = RG_MIN(spare, UPB_RESIDENT_MOST) & ~4095;
    rg_storage_mkdir(RG_BASE_PATH_CACHE);
    winpin_pool(UPB_POOL);
    winpin_resident(resident - UPB_POOL, UPB_LEFT_FREE - UPB_LEFT_ALWAYS, UPB_SWAP_FILE);
    winpin_keep_picture(false);
    winpin_solid_panel(true);
    // High scores and the table's own options: one small text file per table
    rg_storage_mkdir(RG_BASE_PATH_SAVES "/upb");
    snprintf(settingsFile, sizeof settingsFile, RG_BASE_PATH_SAVES "/upb/%s.txt", rg_basename(app->romPath));
    winpin_settings_load(settingsFile);
    // 640x480; the tables' own default is 800x600, and two of them only run in that
    const char *big = winpin_big_pictures(slash + 1);
    if (big)
    {
        char file[RG_PATH_MAX + 24], message[80];
        snprintf(file, sizeof file, "%s/%s", folder, big);
        snprintf(message, sizeof message, _("This table also needs %s."), big);
        if (!rg_storage_exists(file))
            fatal(message);
    }
    winpin_setting("Screen mode", big ? "2" : "1");
    winpin_setting("Old screen mode", big ? "2" : "1");
    // The score panel, by its place in the engine's list: 3 is 600 dots wide. The tables start with 4, 800 dots, which
    // runs over both ends of a 640-wide screen (the engine's own key for the next panel skips it there) and fits an 800-wide
    winpin_setting("Large dotpanel", big ? "4" : "3");

    if (!winpin_open(folder, slash + 1, big ? UPB_ADDRESS_BIG : UPB_ADDRESS_SPACE))
        fatal(winpin_error());
    RG_LOGI("Table %s in %s, %d KB kept in memory and %d KB packed; card %s", slash + 1, folder, (int)(winpin_stats().kept >> 10),
            UPB_POOL >> 10, winpin_stats().swap_direct ? "direct" : "through the C library");

    rg_system_set_tick_rate(WINPIN_FPS);
    app->frameskip = 0;

    int fps = WINPIN_FPS;
    float sampleDebt = 0;
    int skipFrames = 0;
    uint32_t held = 0;
    int64_t loadStart = rg_system_timer(), lastNote = 0;
    bool loading = false;
    uint32_t tapped = 0; // MENU or OPTION pressed while the table was busy, even if let go since

    while (true)
    {
        const int64_t startTime = rg_system_timer();
        uint32_t joystick = rg_input_read_gamepad() | tapped;
        bool drawFrame = !skipFrames;
        bool slowFrame = false;

        tapped = 0;

        // Loading can take minutes, so there MENU goes straight back to the list of tables
        if (loading && (joystick & RG_KEY_MENU))
        {
            RG_LOGI("Left with MENU after loading for %d ms", (int)((startTime - loadStart) / 1000));
            rg_system_exit();
        }

        if (joystick & (RG_KEY_MENU | RG_KEY_OPTION))
        {
            if (joystick & RG_KEY_MENU)
                rg_gui_game_menu();
            else
                rg_gui_options_menu();
            continue;
        }

        for (size_t i = 0; i < RG_COUNT(keymap); i++)
        {
            // Two buttons can stand for one key: it is down while either is
            bool down = false, was = false;
            for (size_t j = 0; j < RG_COUNT(keymap); j++)
                if (keymap[j].key == keymap[i].key)
                {
                    down |= (joystick & keymap[j].button) != 0;
                    was |= (held & keymap[j].button) != 0;
                }
            if (down != was)
                winpin_key(keymap[i].key, down);
        }
        held = joystick;

        // The table's pictures are drawn at the kit's size while it runs
        winpin_target(drawFrame ? currentUpdate->data : NULL);

        // A table loads in one long stretch between two pictures (some hundred million instructions)
        int state;
        do
        {
            state = winpin_step(UPB_PIECE);
            tapped |= rg_input_read_gamepad() & (RG_KEY_MENU | RG_KEY_OPTION);
        } while (state == 0 && !tapped && rg_system_timer() - startTime < UPB_LOADING_AFTER);
        if (state == 0 && tapped && !loading)
            continue; // an ordinary frame, not finished yet: the menu opens, then it goes on
        if (state == 0)
        {
            if (!loading)
                loadStart = startTime;
            loading = true;
            if (startTime - lastNote > 1000000)
            {
                winpin_stats_t s = winpin_stats();
                rg_gui_draw_message(_("Loading the table: %d s\n%d M steps, %d KB\n\nMENU: back to the list"), (int)((startTime - loadStart) / 1000000),
                                    (int)(s.instructions / 1000000), (int)(s.heap_used >> 10));
                lastNote = startTime;
            }
            rg_system_tick(0);
            continue;
        }
        if (state < 0)
        {
            const char *error = winpin_error();
            fatal(error && error[0] ? error : _("The table ended."));
        }
        if (loading)
        {
            winpin_stats_t s = winpin_stats();
            RG_LOGI("Loaded in %d ms: %d M instructions, heap %d KB, pages %d in %d out", (int)((startTime - loadStart) / 1000),
                    (int)(s.instructions / 1000000), (int)(s.heap_used >> 10), (int)s.page_reads, (int)s.page_writes);
            loading = false;
        }

        if (winpin_settings_serial() != settingsSaved && ++settingsWait >= 60)
        {
            settingsWait = 0;
            settingsSaved = winpin_settings_serial(); // the table writes its scores in a burst at game over
            if (!winpin_settings_save(settingsFile))
                RG_LOGW("High scores not saved to %s", settingsFile);
        }

        if (drawFrame)
        {
            slowFrame = !rg_display_sync(false);
            rg_display_submit(currentUpdate, 0);
            shownUpdate = currentUpdate;
            currentUpdate = updates[currentUpdate == updates[0]];
        }

        sampleDebt += WINPIN_RATE / (float)fps;
        int count = (int)sampleDebt;
        sampleDebt -= count;
        winpin_audio((int16_t *)mixbuffer, count);

        int busy = rg_system_timer() - startTime;
        rg_system_tick(busy);
        rg_audio_submit(mixbuffer, count);
        note_time(busy, rg_system_timer() - startTime, drawFrame);
        fps = pick_fps(fps, busy);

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

void winpin_main(void)
{
    rg_gui_alert(_("Ultimate Pinball"), _("Ultimate Pinball needs an ESP32-S3 with 8 MB of PSRAM."));
    rg_system_exit();
}

#endif
