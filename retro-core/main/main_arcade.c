// Classic arcade boards (retro-core/components/arcade): Pac-Man, Galaga, Dig Dug and their relatives.
// Sets are MAME-named zips in the card's roms/arc folder. Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0.
#include "shared.h"
#include "borrow.h"
#include "arcade_pace.h"

#include <arcade.h>
#include <stdlib.h>
#ifdef ESP_PLATFORM
#include <esp_idf_version.h>
#if ESP_IDF_VERSION_MAJOR < 5
#include <soc/soc_memory_layout.h> // esp_ptr_internal, before it moved
#else
#include <esp_memory_utils.h>
#endif
#endif

static rg_app_t *app;
static rg_surface_t *updates[2];
static rg_surface_t *currentUpdate;
static const arc_board_t *board;
static uint8_t *raster; // Not there on a board whose monitor lies flat: it draws straight into the update
static int sideways; // 1: raster shown as it is, for a kit held on its side

static const char *SETTING_SIDEWAYS = "sideways";

void *arc_alloc(size_t size, bool fast)
{
    // MEM_ANY takes internal RAM for small blocks and the PSRAM otherwise
    return rg_alloc(size, fast ? MEM_ANY : MEM_SLOW);
}

// The raster goes to the screen unturned: kit held on its side, or a game whose monitor lies flat
static bool as_is(void)
{
    return sideways || board->rotate == 0;
}

static void set_layout(void)
{
    for (int i = 0; i < 2; i++)
    {
        updates[i]->width = updates[i]->stride = as_is() ? board->width : board->height;
        updates[i]->height = as_is() ? board->height : board->width;
    }
}

static void copy_palette(void)
{
    for (int i = 0; i < 256; i++)
    {
        uint32_t c = arc.palette[i];
        uint16_t v = ((c >> 19) & 0x1F) << 11 | ((c >> 10) & 0x3F) << 5 | ((c >> 3) & 0x1F);
        updates[0]->palette[i] = updates[1]->palette[i] = (v << 8) | (v >> 8);
    }
    arc.palette_dirty = false;
}

static void draw_frame(void)
{
    if (arc.palette_dirty)
        copy_palette();
    if (as_is())
        board->render(currentUpdate->data, board->width);
    else
    {
        board->render(raster, board->width);
        arc_upright(raster, currentUpdate->data, board->height);
    }
}

static void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW)
        rg_display_submit(currentUpdate, 0);
}

static bool screenshot_handler(const char *filename, int width, int height)
{
    return rg_surface_save_image_file(currentUpdate, filename, width, height);
}

static bool save_state_handler(const char *filename)
{
    size_t size = arc_state_size();
    void *data = malloc(size);
    FILE *f = data ? fopen(filename, "wb") : NULL;
    bool ok = false;
    if (f)
    {
        arc_state_save(data);
        ok = fwrite(data, 1, size, f) == size;
        fclose(f);
    }
    free(data);
    return ok;
}

static bool load_state_handler(const char *filename)
{
    size_t size = arc_state_size();
    void *data = malloc(size + 1);
    FILE *f = data ? fopen(filename, "rb") : NULL;
    bool ok = false;
    if (f)
    {
        ok = fread(data, 1, size + 1, f) == size && arc_state_load(data, size);
        fclose(f);
    }
    free(data);
    if (!ok)
        arc_reset();
    return ok;
}

static bool reset_handler(bool hard)
{
    arc_reset();
    return true;
}

static rg_gui_event_t sideways_cb(rg_gui_option_t *opt, rg_gui_event_t event)
{
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        sideways ^= 1;
        rg_settings_set_number(NS_APP, SETTING_SIDEWAYS, sideways);
        set_layout();
        draw_frame();
        return RG_DIALOG_REDRAW;
    }
    strcpy(opt->value, sideways ? _("Sideways") : _("Upright"));
    return RG_DIALOG_VOID;
}

// The board's option switches. A game reads most of them when it starts, so a change shows after Reset.
static rg_gui_event_t dip_cb(rg_gui_option_t *opt, rg_gui_event_t event)
{
    const arc_dip_t *dip = &board->dips[opt->arg];
    int count = 1, now = 0;
    for (const char *p = dip->values; *p; p++)
        count += *p == '|';
    for (int i = 0; i < count; i++)
        if ((arc.dip[dip->bank] & dip->mask) == dip->bits[i])
            now = i;
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        now = (now + (event == RG_DIALOG_NEXT ? 1 : count - 1)) % count;
        arc.dip[dip->bank] = (arc.dip[dip->bank] & ~dip->mask) | dip->bits[now];
        char key[8] = "dip0";
        key[3] += dip->bank;
        rg_settings_set_number(NS_FILE, key, arc.dip[dip->bank]);
    }
    const char *p = dip->values;
    for (int i = 0; i < now; i++)
        p = strchr(p, '|') + 1;
    snprintf(opt->value, 24, "%.*s", (int)strcspn(p, "|"), p);
    return RG_DIALOG_VOID;
}

static void options_handler(rg_gui_option_t *dest)
{
    if (board->rotate) // A flat monitor already fills the screen the way the kit is held
        *dest++ = (rg_gui_option_t){0, _("Screen"), "-", RG_DIALOG_FLAG_NORMAL, &sideways_cb};
    for (int i = 0; board->dips && board->dips[i].name; i++)
        *dest++ = (rg_gui_option_t){i, board->dips[i].name, "-", RG_DIALOG_FLAG_NORMAL, &dip_cb};
    *dest++ = (rg_gui_option_t)RG_DIALOG_END;
}

static const char *place(const void *p)
{
#ifdef ESP_PLATFORM
    return esp_ptr_internal(p) ? "internal RAM" : "PSRAM";
#else
    return "memory";
#endif
}

static void stop(const char *message)
{
    rg_gui_alert(_("Arcade"), message);
    rg_system_exit();
}

void arcade_main(void)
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

    // pacman.zip is the set "pacman"
    char set[20];
    snprintf(set, sizeof(set), "%s", rg_basename(app->romPath));
    set[strcspn(set, ".")] = 0;
    for (char *p = set; *p; p++)
        *p = (*p >= 'A' && *p <= 'Z') ? *p + 32 : *p;
    const arc_game_t *game = arc_find(set);
    if (!game)
        stop(_("This set is not one of the supported games.\nSee docs/lafvin/arcade.md for the list."));

    board = game->board;

    // The buffer that the drawing code works in gains most from internal RAM. It comes before the game's own data,
    // which would break up the one block that is large enough. MEM_FAST falls back to the PSRAM.
    borrow_emulator_memory(NULL);
    if (board->rotate)
        raster = rg_alloc(board->width * board->height, MEM_FAST);
    else
        updates[0] = rg_surface_create(board->width, board->height, RG_PIXEL_PAL565_BE, MEM_FAST);

    arc_zip_dir(rg_dirname(app->romPath));
    const char *error = arc_load(game, AUDIO_SAMPLE_RATE, arc_zip_load);
    arc_zip_close();
    if (error)
        stop(error);
    for (int i = 0; i < 3; i++)
    {
        char key[8] = "dip0";
        key[3] += i;
        arc.dip[i] = rg_settings_get_number(NS_FILE, key, arc.dip[i]);
    }

    // As many pixels upright as sideways: set_layout() turns them
    for (int i = 0; i < 2; i++)
        if (!updates[i])
            updates[i] = rg_surface_create(board->width, board->height, RG_PIXEL_PAL565_BE, MEM_FAST);
    currentUpdate = updates[0];
    RG_LOGI("Picture buffers: drawing %s, screen %s and %s", raster ? place(raster) : "not used",
            place(updates[0]->data), place(updates[1]->data));
    for (int i = 0; i < ARC_MAX_CPUS; i++)
        if (arc.rom[i])
            RG_LOGI("ROM region %d: %d bytes in %s", i, (int)game->region_size[i], place(arc.rom[i]));
    RG_LOGI("Board state: %d bytes in %s", (int)board->state_size, place(arc.state));
    sideways = rg_settings_get_number(NS_APP, SETTING_SIDEWAYS, 0);
    set_layout();

    if (app->bootFlags & RG_BOOT_RESUME)
        rg_emu_load_state(app->saveSlot);

    rg_system_set_tick_rate((int)(board->fps + 0.5f));
    app->frameskip = 0;

    const float samplesPerFrame = AUDIO_SAMPLE_RATE / board->fps;
    float sampleDebt = 0;
    int skipFrames = 0;
    pace_t pace = {0};

    while (true)
    {
        const int64_t startTime = rg_system_timer();
        uint32_t joystick = rg_input_read_gamepad();
        bool drawFrame = !skipFrames;
        bool slowFrame = false;

        if (joystick & (RG_KEY_MENU | RG_KEY_OPTION))
        {
            if (app->frameskip < 0)
                app->frameskip = pace.level; // The menu's top line shows it
            if (joystick & RG_KEY_MENU)
                rg_gui_game_menu();
            else
                rg_gui_options_menu();
            continue;
        }

        // Held on its side the kit's pad turns with the picture
        static const uint16_t pad[3][4] = {
            {ARC_UP, ARC_RIGHT, ARC_DOWN, ARC_LEFT}, // Upright
            {ARC_RIGHT, ARC_DOWN, ARC_LEFT, ARC_UP}, // Kit turned clockwise (raster turned 90)
            {ARC_LEFT, ARC_UP, ARC_RIGHT, ARC_DOWN}, // Kit turned counter-clockwise (raster turned 270)
        };
        const uint16_t *turn = pad[as_is() && board->rotate ? (board->rotate == 90 ? 1 : 2) : 0];
        uint32_t buttons = 0;
        if (joystick & RG_KEY_UP)     buttons |= turn[0];
        if (joystick & RG_KEY_RIGHT)  buttons |= turn[1];
        if (joystick & RG_KEY_DOWN)   buttons |= turn[2];
        if (joystick & RG_KEY_LEFT)   buttons |= turn[3];
        if (joystick & RG_KEY_A)      buttons |= ARC_FIRE;
        if (joystick & RG_KEY_B)      buttons |= ARC_FIRE2;
        if (joystick & RG_KEY_START)  buttons |= ARC_START;
        if (joystick & RG_KEY_SELECT) buttons |= ARC_COIN;

        board->frame(buttons);

        if (drawFrame)
        {
            draw_frame();
            slowFrame = !rg_display_sync(false);
            rg_display_submit(currentUpdate, 0);
            currentUpdate = updates[currentUpdate == updates[0]];
        }

        sampleDebt += samplesPerFrame;
        int count = (int)sampleDebt;
        sampleDebt -= count;
        int16_t mono[count];
        rg_audio_sample_t mixbuffer[count];
        arc_audio(mono, count);
        for (int i = 0; i < count; i++)
            mixbuffer[i].left = mixbuffer[i].right = mono[i];

        int work = rg_system_timer() - startTime;
        rg_system_tick(work);
        rg_audio_submit(mixbuffer, count);

        float speed = rg_system_get_app_speed();
        if (speed > 1.f && app->frameskip > 0) // Fast forward: the system's fixed step
        {
            skipFrames = skipFrames ? skipFrames - 1 : app->frameskip;
        }
        else
        {
            app->frameskip = -1; // Below 0 the system leaves it to us
            skipFrames = pace_next(&pace, work, 1000000 / (board->fps * speed), drawFrame, slowFrame);
        }
    }
}
