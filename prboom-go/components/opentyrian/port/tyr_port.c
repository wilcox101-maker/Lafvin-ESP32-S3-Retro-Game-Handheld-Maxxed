// Runs OpenTyrian as a Retro-Go app: screen, sound, buttons, files and menus.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0-or-later. Guide: docs/lafvin/tyrian.md
#include <rg_system.h>
#include <stdarg.h>
#include <stdio.h>
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#include <esp_heap_caps_init.h>
#endif

#include "tyrian.h"
#include "config.h"
#include "file.h"
#include "joystick.h"
#include "keyboard.h"
#include "loudness.h"
#include "network.h"
#include "nortsong.h"
#include "palette.h"
#include "video.h"
#include "video_scale.h"
#ifdef TYR_SELFTEST
void tyr_selftest_start(bool tyrian);
#endif

#undef exit

#define SAMPLE_RATE 22050 // twice the rate of the game's own sound files
#define SAVE_DIR RG_BASE_PATH_SAVES "/tyrian"

int tyr_engine_main(int argc, char *argv[]);

static rg_app_t *app;
static bool saves_loaded = false;
static char fatal_message[160];

// ------------------------------------------------------------------ messages, time, the end

void tyr_log(int level, const char *format, ...)
{
    char line[160];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    if (level <= 1)
        RG_LOGE("%s", line);
    else if (level == 2)
        RG_LOGW("%s", line);
    else if (level == 3)
        RG_LOGI("%s", line);
}

void tyr_fatal(const char *message)
{
    snprintf(fatal_message, sizeof(fatal_message), "%s", message);
    fatal_message[strcspn(fatal_message, "\r\n")] = 0;
    RG_LOGE("%s", fatal_message);
}

void tyr_exit(int code)
{
    if (code != 0)
    {
            rg_gui_alert("Tyrian", fatal_message[0] ? fatal_message : "Tyrian has stopped.");
    }
    rg_system_exit();
    while (1)
        rg_task_delay(1000);
}

size_t tyr_strlcpy(char *dst, const char *src, size_t size)
{
    size_t length = strlen(src);
    if (size > 0)
    {
        size_t n = RG_MIN(length, size - 1);
        memcpy(dst, src, n);
        dst[n] = 0;
    }
    return length;
}

static int64_t idle_time;

Uint32 tyr_ticks(void)
{
    return rg_system_timer() / 1000;
}

void tyr_delay(Uint32 ms)
{
    const int64_t start = rg_system_timer(), end = start + ms * 1000;
    // The system's clock ticks every 10 ms: sleep through the whole ticks, then wait out the rest
    if (ms >= 10)
        rg_task_delay(ms / 10 * 10);
    while (rg_system_timer() < end)
        continue;
    idle_time += rg_system_timer() - start;
}

// ------------------------------------------------------------------ screen

// The engine draws 320x200 in 256 colours. A finished picture is copied and handed to the display
// task, which sends it while the engine draws the next one.
SDL_Surface *VGAScreen, *VGAScreenSeg, *VGAScreen2, *game_screen;
static SDL_PixelFormat pixel_format = {8, 1};
SDL_PixelFormat *main_window_tex_format = &pixel_format;
int fullscreen_display = 0;
ScalingMode scaling_mode = SCALE_CENTER;
const char *const scaling_mode_names[ScalingMode_MAX] = {"Center", "Integer", "Fit 8:5", "Fit 4:3"};
uint scaler = 0;
const struct Scalers scalers[] = {{vga_width, vga_height, NULL, NULL, "None"}};
const uint scalers_count = 1;

static rg_surface_t *updates[2];
static rg_surface_t *current_update;
static int64_t last_tick;

// Fast memory for the pictures, as far as it goes: sound, card and display need some as well
static uint32_t picture_memory(void)
{
#ifdef ESP_PLATFORM
    size_t left = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    size_t block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (left < vga_width * vga_height + 48 * 1024 || block < vga_width * vga_height + 64)
        return MEM_SLOW;
#endif
    return MEM_FAST;
}

static SDL_Surface *create_screen(void)
{
    SDL_Surface *surface = calloc(1, sizeof(*surface));
    surface->format = &pixel_format;
    surface->w = vga_width;
    surface->h = vga_height;
    surface->pitch = vga_width;
    surface->pixels = rg_alloc(vga_width * vga_height, picture_memory());
    return surface;
}

void init_video(void)
{
    game_screen = create_screen(); // where play is drawn: the busiest one first
    VGAScreen = VGAScreenSeg = create_screen();
    for (int i = 0; i < 2; i++)
        updates[i] = rg_surface_create(vga_width, vga_height, RG_PIXEL_PAL565_BE, picture_memory());
    VGAScreen2 = create_screen();
    current_update = updates[0];
}

void deinit_video(void) {}
void video_on_win_resize(void) {}
void reinit_fullscreen(int new_display) {}
void toggle_fullscreen(void) {}
bool init_scaler(unsigned int new_scaler) { return true; }
void set_scaler_by_name(const char *name) {}
bool set_scaling_mode_by_name(const char *name) { return true; }
void mapScreenPointToWindow(Sint32 *x, Sint32 *y) {}
void mapWindowPointToScreen(Sint32 *x, Sint32 *y) {}
void scaleWindowDistanceToScreen(Sint32 *x, Sint32 *y) {}

void tyr_fill_rect(SDL_Surface *surface, const SDL_Rect *rect, Uint8 color)
{
    int x = 0, y = 0, w = surface->w, h = surface->h;
    if (rect)
    {
        x = RG_MAX(rect->x, 0);
        y = RG_MAX(rect->y, 0);
        w = RG_MIN(rect->x + rect->w, surface->w) - x;
        h = RG_MIN(rect->y + rect->h, surface->h) - y;
    }
    for (; h > 0 && w > 0; h--, y++)
        memset((Uint8 *)surface->pixels + y * surface->pitch + x, color, w);
}

void JE_clr256(SDL_Surface *screen)
{
    tyr_fill_rect(screen, NULL, 0);
}

static void tick(void)
{
    int64_t now = rg_system_timer();
    rg_system_tick(RG_MAX(0, (int)(now - last_tick - idle_time)));
    last_tick = now;
    idle_time = 0;
}

void scale_and_render_screen(SDL_Surface *surface)
{
    rg_surface_t *update = updates[current_update == updates[0]];
    memcpy(update->data, surface->pixels, vga_width * vga_height);
    for (int i = 0; i < 256; i++)
        update->palette[i] = rgb_palette[i];
    current_update = update;
}

void present_screen(void)
{
    int64_t start = rg_system_timer();
    rg_display_submit(current_update, 0); // waits until the picture before this one has been sent
    idle_time += rg_system_timer() - start;
    tick();
}

void JE_showVGA(void)
{
    scale_and_render_screen(VGAScreen);
    present_screen();
}

// ------------------------------------------------------------------ sound

static SDL_AudioSpec audio_spec;
static rg_mutex_t *audio_mutex;
static volatile bool audio_running, audio_held;

static void audio_task(void *arg)
{
    const int count = audio_spec.samples;
    Sint16 *mono = rg_alloc(count * sizeof(Sint16), MEM_FAST);
    rg_audio_sample_t *stereo = rg_alloc(count * sizeof(rg_audio_sample_t), MEM_FAST);

    while (1)
    {
        if (audio_held)
        {
            // Submitting silence would keep the sound device's lock busy, and the menus need it
            rg_task_delay(10);
            continue;
        }
        if (audio_running)
        {
            rg_mutex_take(audio_mutex, -1);
            audio_spec.callback(NULL, (Uint8 *)mono, count * sizeof(Sint16));
            rg_mutex_give(audio_mutex);
        }
        else
            memset(mono, 0, count * sizeof(Sint16));
        for (int i = 0; i < count; i++)
            stereo[i].left = stereo[i].right = mono[i];
        rg_audio_submit(stereo, count);
    }
}

SDL_AudioDeviceID tyr_audio_open(const SDL_AudioSpec *want, SDL_AudioSpec *got)
{
    audio_spec = *want;
    audio_spec.freq = SAMPLE_RATE;
    audio_spec.samples = 256;
    *got = audio_spec;
    return rg_task_create("tyr_sound", &audio_task, NULL, 4096, RG_TASK_PRIORITY_2, 1) ? 1 : 0;
}

void tyr_audio_pause(bool pause) { audio_running = !pause; }
void tyr_audio_lock(void) { rg_mutex_take(audio_mutex, -1); }
void tyr_audio_unlock(void) { rg_mutex_give(audio_mutex); }

int tyr_audio_cvt_init(SDL_AudioCVT *cvt, int src_rate, int dst_rate)
{
    *cvt = (SDL_AudioCVT){.times = dst_rate / src_rate, .len_mult = dst_rate / src_rate * sizeof(Sint16)};
    return cvt->times > 0 ? 1 : -1;
}

int tyr_audio_cvt_run(SDL_AudioCVT *cvt)
{
    const Sint8 *src = (Sint8 *)cvt->buf;
    Sint16 *dst = (Sint16 *)cvt->buf;
    cvt->len_cvt = cvt->len * cvt->len_mult;
    // In place, so from the end; steps between two samples are drawn as a line
    int next = 0;
    for (int i = cvt->len - 1; i >= 0; i--)
    {
        int sample = src[i];
        for (int j = cvt->times - 1; j >= 0; j--)
            dst[i * cvt->times + j] = (sample * (cvt->times - j) + next * j) * 256 / cvt->times;
        next = sample;
    }
    return 0;
}

// ------------------------------------------------------------------ buttons

static const struct { uint32_t button; SDL_Scancode key; const char *name; } keymap[] = {
    {RG_KEY_UP, SDL_SCANCODE_UP, "Up"},
    {RG_KEY_DOWN, SDL_SCANCODE_DOWN, "Down"},
    {RG_KEY_LEFT, SDL_SCANCODE_LEFT, "Left"},
    {RG_KEY_RIGHT, SDL_SCANCODE_RIGHT, "Right"},
    {RG_KEY_A, TYR_KEY_A, "A"},
    {RG_KEY_B, TYR_KEY_B, "B"},
    {RG_KEY_SELECT, TYR_KEY_SELECT, "SELECT"},
    {RG_KEY_START, TYR_KEY_START, "START"},
};

const char *tyr_key_name(SDL_Scancode key)
{
    for (size_t i = 0; i < RG_COUNT(keymap); i++)
        if (keymap[i].key == key)
            return keymap[i].name;
    return "";
}

SDL_Scancode tyr_key_from_name(const char *name)
{
    for (size_t i = 0; i < RG_COUNT(keymap); i++)
        if (strcmp(keymap[i].name, name) == 0)
            return keymap[i].key;
    return SDL_SCANCODE_UNKNOWN;
}

static uint32_t pad_events, pad_down;       // buttons not yet reported, buttons as last reported
static int64_t repeat_time;                 // when a held direction next counts as pressed again
static SDL_Scancode injected_key;           // a key the kit has no button for, pressed from our menu
static int64_t injected_until;
static char typed[96];                      // keys to feed to a name field, one on each poll
static size_t typed_at;
static bool text_wanted, polled_one;
static bool focus_sent;

static void hold_game(bool hold)
{
    if (hold)
        audio_held = true;
    rg_audio_set_mute(hold); // also empties the buffers, so that no note hangs
    audio_held = hold;
    if (!hold)
    {
        rg_input_wait_for_key(RG_KEY_ALL, false, 1000);
        pad_down = pad_events = 0;
        memset(keysactive, 0, sizeof(keysactive));
        rg_display_force_redraw();
        if (current_update)
            rg_display_submit(current_update, 0);
        last_tick = rg_system_timer();
        idle_time = 0;
    }
}

static void press_key(SDL_Scancode key)
{
    injected_key = key;
    injected_until = 0;
}

static void game_menu(void)
{
    const rg_gui_option_t choices[] = {
        {0, _("Continue"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        {1, "Tyrian menu", NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        {2, "Pause", NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        {3, _("Options"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        {4, _("About"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
#ifdef RG_SLEEP_WAKE_GPIO
        {7, _("Sleep"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        {5, "Shut down", NULL, RG_DIALOG_FLAG_NORMAL, NULL},
#endif
        {6, _("Quit"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        RG_DIALOG_END,
    };
    SDL_Scancode key = 0;

    hold_game(true);
    switch (rg_gui_dialog("Tyrian", choices, 0))
    {
        case 1: key = SDL_SCANCODE_ESCAPE; break;
        case 2: key = SDL_SCANCODE_P; break;
        case 3: rg_gui_options_menu(); break;
        case 4: rg_gui_about_menu(); break;
#ifdef RG_SLEEP_WAKE_GPIO
        case 7: rg_system_sleep(); break;
        case 5: rg_system_shutdown(); break;
#endif
        case 6: rg_system_exit(); break;
    }
    hold_game(false);
    if (key)
        press_key(key);
}

// Names of saved games and high scores are typed on Retro-Go's keyboard, then handed to the game's
// own name field as key presses: rub out what is there, the text, confirm.
void tyr_text_input(bool start)
{
    text_wanted = start;
    typed[0] = typed_at = 0;
}

static void ask_for_text(void)
{
    static char last_name[16];
    text_wanted = false;
    hold_game(true);
    char *text = rg_gui_input_str("Tyrian", "Name (up to 14 letters)", last_name);
    hold_game(false);
    if (text)
    {
        snprintf(last_name, 15, "%s", text);
        memset(typed, '\b', 28);
        snprintf(typed + 28, sizeof(typed) - 28, "%s\r", last_name);
        free(text);
    }
    else
        strcpy(typed, "\x1b");
    typed_at = 0;
}

static bool key_event(SDL_Event *event, SDL_Scancode key, bool down, bool repeat)
{
    event->type = down ? SDL_KEYDOWN : SDL_KEYUP;
    event->key.state = down;
    event->key.repeat = repeat;
    event->key.keysym.scancode = key;
    return true;
}

// One call per event until there are none, as SDL_PollEvent
bool tyr_poll_event(SDL_Event *event)
{
    memset(event, 0, sizeof(*event));

    if (!focus_sent)
    {
        event->type = SDL_WINDOWEVENT;
        event->window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
        return focus_sent = true;
    }

    if (text_wanted)
        ask_for_text();

    if (typed[typed_at])
    {
        // One key each time the game looks: its name fields take one per picture
        if ((polled_one = !polled_one) == false)
            return false;
        char ch = typed[typed_at++];
        if (ch == '\b' || ch == '\r' || ch == '\x1b')
            return key_event(event, ch == '\b' ? SDL_SCANCODE_BACKSPACE : ch == '\r' ? SDL_SCANCODE_RETURN : SDL_SCANCODE_ESCAPE, true, true);
        event->type = SDL_TEXTINPUT;
        event->text.text[0] = ch;
        return true;
    }
    polled_one = false;

    const int64_t now = rg_system_timer();
    if (injected_key)
    {
        if (!injected_until)
        {
            injected_until = now + 100000;
            return key_event(event, injected_key, true, false);
        }
        if (now >= injected_until)
        {
            SDL_Scancode key = injected_key;
            injected_key = 0;
            return key_event(event, key, false, false);
        }
    }

    // A still picture sends nothing, but the system expects a sign of life
    if (now - last_tick > 250000)
        tick();

    uint32_t pad = rg_input_read_gamepad();
    if (pad & (RG_KEY_MENU | RG_KEY_OPTION))
    {
        if (pad & RG_KEY_MENU)
            game_menu();
        else
        {
            hold_game(true);
            rg_gui_options_menu();
            hold_game(false);
        }
        return false;
    }

    pad_events = pad ^ pad_down;
    for (size_t i = 0; i < RG_COUNT(keymap); i++)
    {
        if (pad_events & keymap[i].button)
        {
            bool down = pad & keymap[i].button;
            pad_down ^= keymap[i].button;
            if (down)
                repeat_time = now + 400000;
            return key_event(event, keymap[i].key, down, false);
        }
    }

    // Held directions repeat, for menus
    if ((pad & (RG_KEY_UP|RG_KEY_DOWN|RG_KEY_LEFT|RG_KEY_RIGHT)) && now >= repeat_time)
    {
        repeat_time = now + 80000;
        for (size_t i = 0; i < 4; i++)
            if (pad & keymap[i].button)
                return key_event(event, keymap[i].key, true, true);
    }
    return false;
}

// The kit has no joystick in OpenTyrian's sense and no network play
bool ignore_joystick = true, joydown = false;
int joysticks = 0, joystick_repeat_delay = 300;
Joystick *joystick = NULL;
int joystick_axis_reduce(int j, int value) { return 0; }
bool joystick_analog_angle(int j, float *angle) { return false; }
void poll_joystick(int j) {}
void poll_joysticks(void) {}
void push_joysticks_as_keyboard(void) {}
void init_joysticks(void) {}
void deinit_joysticks(void) {}
void reset_joystick_assignments(int j) {}
void joystick_assignments_to_string(char *buffer, size_t size, const Joystick_assignment *a) { buffer[0] = 0; }
bool detect_joystick_assignment(int j, Joystick_assignment *a) { return false; }
bool joystick_assignment_cmp(const Joystick_assignment *a, const Joystick_assignment *b) { return false; }

bool isNetworkGame = false;
int network_delay = 1;
char *network_opponent_host = NULL;
Uint16 network_player_port = 0, network_opponent_port = 0;
static char no_name[1];
char *network_player_name = no_name, *network_opponent_name = no_name;
uint thisPlayerNum = 0;
JE_boolean haltGame, moveOk, pauseRequest, skipLevelRequest, helpRequest, nortShipRequest;
JE_boolean yourInGameMenuRequest, inGameMenuRequest;

// ------------------------------------------------------------------ Retro-Go

static rg_gui_event_t volume_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    JE_word *volume = option->arg ? &fxVolume : &tyrMusicVolume;
    int step = (*volume * 10 + 127) / 255;
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        step = RG_MIN(RG_MAX(step + (event == RG_DIALOG_NEXT ? 1 : -1), 0), 10);
        *volume = step * 255 / 10;
        set_volume(tyrMusicVolume, fxVolume);
    }
    sprintf(option->value, "%d%%", step * 10);
    return RG_DIALOG_VOID;
}

static void options_handler(rg_gui_option_t *dest)
{
    *dest++ = (rg_gui_option_t){0, _("Music"), "-", RG_DIALOG_FLAG_NORMAL, &volume_cb};
    *dest++ = (rg_gui_option_t){1, "Effects", "-", RG_DIALOG_FLAG_NORMAL, &volume_cb};
    *dest++ = (rg_gui_option_t)RG_DIALOG_END;
}

static bool screenshot_handler(const char *filename, int width, int height)
{
    return current_update && rg_surface_save_image_file(current_update, filename, width, height);
}

static void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW && current_update)
        rg_display_submit(current_update, 0);
    else if (event == RG_EVENT_SHUTDOWN)
    {
        audio_held = true;
        if (saves_loaded) // settings and high scores; saved games are written when they are made
        {
            saveConfiguration();
            saveSaves();
        }
    }
}

void tyr_saves_loaded(void) { saves_loaded = true; }

// Tyrian's own variables take over half a megabyte of external memory. Doom shares this app and has
// use for it, so when Tyrian isn't what was started that memory joins the heap.
void tyr_release_memory(void)
{
#if defined(ESP_PLATFORM) && defined(CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY)
    extern char _tyr_variables_start[], _tyr_variables_end[]; // from linker.lf
    // The same abilities ESP-IDF gives the external memory in esp_psram_extram_add_to_heap_allocator()
    const uint32_t caps[] = {MALLOC_CAP_SPIRAM | MALLOC_CAP_DEFAULT, 0, MALLOC_CAP_8BIT | MALLOC_CAP_32BIT};
    intptr_t start = ((intptr_t)_tyr_variables_start + 15) & ~15;
    intptr_t end = (intptr_t)_tyr_variables_end & ~15;
    if (heap_caps_add_region_with_caps(caps, start, end) == ESP_OK)
        RG_LOGI("Tyrian's %d KB of external memory joined the heap", (int)(end - start) / 1024);
    else
        RG_LOGW("Tyrian's external memory could not join the heap");
#endif
#ifdef TYR_SELFTEST
    tyr_selftest_start(false);
#endif
}

static void engine_task(void *arg)
{
    char *argv[] = {"opentyrian", NULL};
    int code = tyr_engine_main(1, argv);
    tyr_exit(code);
}

void tyrian_main(void)
{
    const rg_handlers_t handlers = {
        .screenshot = &screenshot_handler,
        .event = &event_handler,
        .options = &options_handler,
    };
    app = rg_system_reinit(SAMPLE_RATE, &handlers, NULL);
    rg_system_set_tick_rate(35);

    static char data_dir[RG_PATH_MAX];
    snprintf(data_dir, sizeof(data_dir), "%s", rg_dirname(app->romPath));
    customDataDirPath = data_dir;
    rg_storage_mkdir(SAVE_DIR);
    customUserDirPath = SAVE_DIR;

#ifdef ESP_PLATFORM
    // The engine makes thousands of small allocations (one for each picture). Keep them all out of
    // the fast memory, which the screens above all need.
    heap_caps_malloc_extmem_enable(0);
#endif

#ifdef TYR_SELFTEST
    tyr_selftest_start(true);
#endif
    audio_mutex = rg_mutex_create(); // the engine sets its volume before it opens the sound
    last_tick = rg_system_timer();
#ifdef ESP_PLATFORM
    // The main task has 8 KB. The engine used 6 KB in QEMU, and its credits and films want a few more
    rg_task_create("tyrian", &engine_task, NULL, 20 * 1024, RG_TASK_PRIORITY_1, 0);
    while (1)
        rg_task_delay(60000);
#else
    engine_task(NULL);
#endif
}
