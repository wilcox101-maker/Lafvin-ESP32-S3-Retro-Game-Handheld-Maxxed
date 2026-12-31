#include "shared.h"

#ifndef SNES_OLD_CORE // see retro-core/CMakeLists.txt
#include "borrow.h"
#include "fast_code.h"
#include <snes_core.h>
#include <math.h>
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

#include "snes_buttons.h"
#ifdef SNESSPEED
#include "snes_speedtest.h"
#endif

// In the order of the bits SNES_PAD_B to SNES_PAD_R
static const char *SNES_BUTTONS[] = {
	"B", "Y", "Select", "Start", "Up", "Down", "Left", "Right", "A", "X", "L", "R"
};

static rg_app_t *app;
static rg_surface_t *updates[2];
static rg_surface_t *currentUpdate; // the picture shown last
static rg_surface_t *readyUpdate;   // drawn, and not handed to the screen yet
static rg_audio_sample_t *audioBuffer;

static rg_task_t *helper, *drawer;

static bool apu_enabled = true;
static bool lowpass_filter = false;

static int keymap_id = KEYMAP_DEFAULT;
static keymap_t keymap;

#define OLD_STATE "SNES9X_"
static const char *SETTING_KEYMAP = "keymap";
static const char *SETTING_APU_EMULATION = "apu";
static const char *SETTING_BUTTONS_SHOWN = "buttons_shown";
// --- MAIN

static void update_keymap(int id)
{
    keymap_id = id % KEYMAPS_COUNT;
    keymap = KEYMAPS[keymap_id];
}

static bool screenshot_handler(const char *filename, int width, int height)
{
    return rg_surface_save_image_file(currentUpdate, filename, width, height);
}

// Save states of Snes9x, which this app used before, start like this
static bool is_snes9x_state(const char *filename)
{
    char start[8] = {0};
    FILE *file = fopen(filename, "rb");
    if (!file)
        return false;
    bool found = fread(start, sizeof(start), 1, file) == 1 && memcmp(start, OLD_STATE, strlen(OLD_STATE)) == 0;
    fclose(file);
    return found;
}

// A new save would take the old one's place: the old one stays on the card as <name>.snes9x
static bool keep_snes9x_state(const char *filename)
{
    char old[RG_PATH_MAX + 8], kept[RG_PATH_MAX + 16];
    snprintf(old, sizeof(old), "%s", filename); // This is <name>.new, see rg_emu_save_state
    char *ext = strrchr(old, '.');
    if (!ext || strcmp(ext, ".new"))
        return true;
    *ext = 0;
    if (!is_snes9x_state(old))
        return true;
    snprintf(kept, sizeof(kept), "%s.snes9x", old);
    return !rg_storage_exists(kept) && rename(old, kept) == 0;
}

static bool save_state_handler(const char *filename)
{
    return keep_snes9x_state(filename) && snes_core_save(filename);
}

static bool load_state_handler(const char *filename)
{
    if (snes_core_load(filename))
        return true;
    rg_gui_alert(_("Load failed"), is_snes9x_state(filename)
        ? "This save is from the old SNES\nemulator (Snes9x). It stays on\nthe card."
        : "This save comes from another\nversion of the SNES emulator.");
    return false;
}

static bool reset_handler(bool hard)
{
    snes_core_reset(hard);
    return true;
}

static void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW)
    {
        rg_display_submit(currentUpdate, 0);
    }
}

static rg_gui_event_t apu_toggle_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        apu_enabled = !apu_enabled;
        rg_settings_set_number(NS_APP, SETTING_APU_EMULATION, apu_enabled);
    }

    strcpy(option->value, apu_enabled ? _("On") : _("Off"));

    return RG_DIALOG_VOID;
}

static rg_gui_event_t lowpass_filter_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
        lowpass_filter = !lowpass_filter;

    strcpy(option->value, lowpass_filter ? _("On") : _("Off"));

    return RG_DIALOG_VOID;
}

static rg_gui_event_t change_keymap_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        if (event == RG_DIALOG_PREV && --keymap_id < 0)
            keymap_id = KEYMAPS_COUNT - 1;
        if (event == RG_DIALOG_NEXT && ++keymap_id > KEYMAPS_COUNT - 1)
            keymap_id = 0;
        update_keymap(keymap_id);
        rg_settings_set_number(NS_APP, SETTING_KEYMAP, keymap_id);
        return RG_DIALOG_REDRAW;
    }

    if (event == RG_DIALOG_ENTER)
    {
        return RG_DIALOG_CANCEL;
    }

    if (option->arg == -1)
    {
        strcat(strcat(strcpy(option->value, "< "), keymap.name), " >");
    }
    else if (option->arg >= 0)
    {
        int local_button = keymap.keys[option->arg].local_mask;
        int mod_button = keymap.keys[option->arg].mod_mask;
        int snes_button = log2(keymap.keys[option->arg].snes_mask); // convert bitmask to bit number

        if (!local_button || (local_button & (RG_KEY_UP|RG_KEY_DOWN|RG_KEY_LEFT|RG_KEY_RIGHT)))
        {
            option->flags = RG_DIALOG_FLAG_HIDDEN;
            return RG_DIALOG_VOID;
        }

        if (keymap.keys[option->arg].mod_mask)
            sprintf(option->value, "%s + %s", rg_input_get_key_name(mod_button), rg_input_get_key_name(local_button));
        else
            sprintf(option->value, "%s", rg_input_get_key_name(local_button));

        option->label = SNES_BUTTONS[snes_button];
        option->flags = RG_DIALOG_FLAG_NORMAL;
    }

    return RG_DIALOG_VOID;
}

static rg_gui_event_t menu_keymap_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_ENTER)
    {
        const rg_gui_option_t options[] = {
            {-1, _("Profile"), "-", RG_DIALOG_FLAG_NORMAL, &change_keymap_cb},
            {-2, "", NULL, RG_DIALOG_FLAG_MESSAGE, NULL},
            {-3, "SNES  ", "handheld", RG_DIALOG_FLAG_MESSAGE, NULL},
            {0, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {1, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {2, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {3, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {4, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {5, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {6, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {7, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {8, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {9, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {10, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {11, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {12, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {13, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {14, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            {15, "-", "-", RG_DIALOG_FLAG_HIDDEN, &change_keymap_cb},
            RG_DIALOG_END,
        };
        rg_gui_dialog(option->label, options, 0);
        return RG_DIALOG_REDRAW;
    }

    strcpy(option->value, keymap.name);
    return RG_DIALOG_VOID;
}

// Once, at the first SNES game: nobody finds Start behind MENU by trying (OPTION > Controls shows it at any time)
static void show_buttons_once(void)
{
    if (rg_settings_get_number(NS_APP, SETTING_BUTTONS_SHOWN, 0))
        return;
    char text[400];
    describe_buttons(&keymap, text, sizeof(text));
    rg_gui_alert(_("Buttons in SNES games"), text);
    rg_settings_set_number(NS_APP, SETTING_BUTTONS_SHOWN, 1);
    rg_settings_commit();
}

void *snes_core_fast_memory(size_t size)
{
    void *memory = NULL;
#ifdef ESP_PLATFORM
    memory = heap_caps_calloc(1, size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    RG_LOGI("Picture memory is %s", memory ? "internal" : "external");
#endif
    return memory ? memory : calloc(1, size);
}

// Only the main core gives pictures to the screen, because it also draws the menus there: a picture that comes while a
// menu or the hourglass is drawn would mix with it. The screen's task keeps a picture's memory until the next one is
// taken, so with two of them the other one is free again after this.
static void show_picture(bool wait)
{
    if (snes_core_unfinished() || !readyUpdate || (!wait && !rg_display_sync(false)))
        return;
#ifdef SNESSPEED
    int64_t submitTime = rg_system_timer();
#endif
    currentUpdate = readyUpdate;
    readyUpdate = NULL;
    rg_display_submit(currentUpdate, 0);
#ifdef SNESSPEED
    snes_speed_clocks[3] += (rg_system_timer() - submitTime) * 240;
#endif
}

// The main core comes here every eight lines
static void wake_helper(void)
{
    show_picture(false);
    if (rg_task_messages_waiting(helper) == 0)
        rg_task_send(helper, &(rg_task_msg_t){0});
}

// The sound processor's work, on the chip's other core. The main core waits for nothing: what is not done in time
// it does itself (snes_core.h).
static void helper_task(void *arg)
{
    rg_task_msg_t msg;
    helper = rg_task_current();
    snes_core_set_helper(&wake_helper); // From here on, because the task's messages work only once it runs
    while (rg_task_receive(&msg))
    {
        while (snes_core_help())
            continue;
    }
}

static void wake_drawer(void)
{
    if (rg_task_messages_waiting(drawer) == 0)
        rg_task_send(drawer, &(rg_task_msg_t){0});
}

// By the task below, or by the main core when it finished the picture itself
static void picture_finished(uint16_t *picture)
{
    readyUpdate = updates[picture == updates[1]->data];
}

// The drawing, on the chip's other core too, while the main core plays on (free-snes/src/picture.c)
static void drawer_task(void *arg)
{
    rg_task_msg_t msg;
    drawer = rg_task_current();
    snes_core_set_drawer(&wake_drawer, &picture_finished);
    while (rg_task_receive(&msg))
    {
        while (snes_core_draw())
            continue;
    }
}

// A gentle low pass, a third of the way to each new sample
static void filter_sound(rg_audio_sample_t *samples, int count)
{
    static int left, right;
    for (int i = 0; i < count; ++i)
    {
        left += (samples[i].left * 256 - left) * 2 / 5;
        right += (samples[i].right * 256 - right) * 2 / 5;
        samples[i].left = left / 256;
        samples[i].right = right / 256;
    }
}

static void options_handler(rg_gui_option_t *dest)
{
    *dest++ = (rg_gui_option_t){0, _("Audio enable"), "-", RG_DIALOG_FLAG_NORMAL, &apu_toggle_cb};
    *dest++ = (rg_gui_option_t){0, _("Audio filter"), "-", RG_DIALOG_FLAG_NORMAL, &lowpass_filter_cb};
    *dest++ = (rg_gui_option_t){0, _("Controls"),     "-", RG_DIALOG_FLAG_NORMAL, &menu_keymap_cb};
    *dest++ = (rg_gui_option_t)RG_DIALOG_END;
}

// The emulator is about 140 KB of code, over four times the instruction cache, and the second core draws the screen
// through the same cache (names from borrow.lf)
static void move_code(void)
{
#ifdef CONFIG_IDF_TARGET_ESP32S3
    extern const char _snes_code_start[], _snes_code_end[], _snes_tables_start[], _snes_tables_end[];
    extern const char _screen_code_start[], _screen_code_end[];
    fast_code_add("the SNES core", _snes_code_start, _snes_code_end);
    fast_code_add("the SNES core's tables", _snes_tables_start, _snes_tables_end);
    fast_code_add("the screen's code", _screen_code_start, _screen_code_end);
#endif
}

#ifdef SNESTEST
#include "snes_selftest.h"
#endif

void snes_main(void)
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

    apu_enabled = rg_settings_get_number(NS_APP, SETTING_APU_EMULATION, 1);

    for (int i = 0; i < 2; i++)
    {
        updates[i] = rg_surface_create(SNES_CORE_WIDTH, SNES_CORE_ROWS, RG_PIXEL_565_LE, 0);
        updates[i]->height = SNES_CORE_HEIGHT;
    }
    currentUpdate = updates[0];

    audioBuffer = (rg_audio_sample_t *)malloc(AUDIO_BUFFER_LENGTH * sizeof(rg_audio_sample_t));

    update_keymap(rg_settings_get_number(NS_APP, SETTING_KEYMAP, KEYMAP_DEFAULT));

    void *rom;
    size_t romSize;
    bool loaded = rg_extension_match(app->romPath, "zip")
        ? rg_storage_unzip_file(app->romPath, NULL, &rom, &romSize, 0)
        : rg_storage_read_file(app->romPath, &rom, &romSize, 0);
    if (!loaded)
        RG_PANIC("ROM loading failed!");

    borrow_emulator_memory("snes"); // The other emulators' data makes room for the picture memory, which is read most
    const char *problem = snes_core_start(rom, romSize);
    if (problem)
    {
        rg_gui_alert(_("SNES"), problem);
        rg_system_exit();
    }
    move_code();

    // Without the helper the sound processor runs on this core too, only slower. It goes before the screen's task
    // (priority 6): that one works for milliseconds, and if it stopped the helper in the middle of a piece, this core
    // would wait for both.
    rg_task_create("snes_sound", &helper_task, NULL, 3 * 1024, RG_TASK_PRIORITY_7, 1);
    // The drawing comes after both: a picture that is late is only left out, while late sound is heard
    snes_core_set_drawer(NULL, &picture_finished);
    rg_task_create("snes_picture", &drawer_task, NULL, 4 * 1024, RG_TASK_PRIORITY_5, 1);

    if (app->bootFlags & RG_BOOT_RESUME)
    {
        rg_emu_load_state(app->saveSlot);
    }

    // The sound goes out at the rate the sound chip makes it: 534 samples a frame, 640 in PAL games. To fit it to
    // 32000 a second one sample in 534 had to go, and that hole in every frame was heard as static under each tone.
    const int tickRate = snes_core_is_pal() ? 50 : 60;
    const int samples = snes_core_is_pal() ? SNES_CORE_SAMPLES_PAL : SNES_CORE_SAMPLES_NTSC;
    rg_system_set_tick_rate(tickRate);
    app->sampleRate = samples * tickRate; // The menu's Speed goes by this
    rg_audio_set_sample_rate(app->sampleRate);
    app->frameskip = 3;

    // A drawn frame takes much longer than a skipped one. Two frames of sound carry the game over it; with less the
    // sound runs dry, and that time is lost although the skipped frames after it have some to spare.
    rg_audio_set_largest_submit(2 * samples);

#ifndef SNESTEST // Nobody is there to press OK
    show_buttons_once();
#endif

    bool menuCancelled = false;
    bool menuPressed = false;
    int skipFrames = 0;
    int postponed = 0;
    int nextUpdate = 0;

    while (1)
    {
        uint32_t joystick = rg_input_read_gamepad();

        if (menuPressed && !(joystick & RG_KEY_MENU))
        {
            if (!menuCancelled)
            {
                rg_task_delay(50);
                rg_gui_game_menu();
            }
            menuCancelled = false;
        }
        else if (joystick & RG_KEY_OPTION)
        {
            rg_gui_options_menu();
        }

        menuPressed = joystick & RG_KEY_MENU;

        if (menuPressed && joystick & ~RG_KEY_MENU)
        {
            menuCancelled = true;
        }

        int64_t startTime = rg_system_timer();
        bool drawFrame = (skipFrames == 0);
        show_picture(false);
        // While the last picture isn't on its way to the screen, the next one begins a frame later: the game goes on
        if (drawFrame && (snes_core_unfinished() || readyUpdate) && ++postponed < 4)
            drawFrame = false;
        if (drawFrame)
        {
            postponed = 0;
            snes_core_finish();
            show_picture(true);
        }

#ifdef SNESTEST
        joystick = selftest_buttons();
#endif

#ifdef SNESSPEED
        speedtest_core(true, drawFrame);
#endif
        snes_core_frame(updates[nextUpdate]->data, read_buttons(&keymap, joystick), drawFrame);
#ifdef SNESSPEED
        speedtest_core(false, drawFrame);
#endif

        nextUpdate ^= drawFrame;

        snes_core_sound((int16_t *)audioBuffer, samples);
        if (!apu_enabled)
            memset(audioBuffer, 0, samples * sizeof(rg_audio_sample_t));
        else if (lowpass_filter)
            filter_sound(audioBuffer, samples);

        rg_system_tick(rg_system_timer() - startTime);

#ifdef SNESTEST
        selftest_frame(currentUpdate, drawFrame, rg_system_timer() - startTime);
#endif

#ifdef SNESSPEED
        speedtest_frame(drawFrame, rg_system_timer() - startTime, app->frameTime);
#endif

        rg_audio_submit(audioBuffer, samples);

        if (drawFrame)
        {
            int elapsed = rg_system_timer() - startTime;
            if (app->frameskip > 0)
                skipFrames = app->frameskip;
            else if (elapsed > app->frameTime + 1500) // Allow some jitter
                skipFrames = 1; // (elapsed / frameTime)
        }
        else if (skipFrames > 0)
        {
            skipFrames--;
        }
    }
}
#endif
