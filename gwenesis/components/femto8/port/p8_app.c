// Runs PICO-8 carts as a Retro-Go app: screen, time, buttons, memory, sound output and menus.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as femto8's own (../LICENSE). Guide: docs/lafvin/pico8.md
#include <rg_system.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#include <esp_memory_utils.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#endif

#include "p8_audio.h"
#include "p8_dialog.h"
#include "p8_emu.h"
#include "p8_input.h"
#include "p8_lua.h"
#include "pico8_app.h"
#ifdef P8_SELFTEST
void p8_selftest_start(void);
#endif

#define SAVE_DIR RG_BASE_PATH_SAVES "/pico8"
#define SETTING_SWAP "SwapOX"

static rg_app_t *app;
static rg_surface_t *updates[2];
static rg_surface_t *shown;             // the picture on the screen, NULL before the first
static int64_t last_tick, idle_time;
static int left_out;                    // pictures not sent since the last one that was
static bool swap_buttons;

// ------------------------------------------------------------------ time

int64_t p8_port_timer(void)
{
    return rg_system_timer();
}

void p8_port_tick(void)
{
    const int64_t now = rg_system_timer();
    rg_system_tick(RG_MAX(0, (int)(now - last_tick - idle_time)));
    last_tick = now;
    idle_time = 0;
}

unsigned p8_port_frame_time(unsigned fps)
{
    if (rg_system_get_tick_rate() != fps)
        rg_system_set_tick_rate(fps);
    return app->frameTime;
}

void p8_port_wait_until(int64_t time)
{
    const int64_t start = rg_system_timer();
    // The system's clock ticks every 10 ms, and a delay may end one tick late: sleep through what is
    // surely idle, then watch the time
    const int sleep = (time - start) / 1000 - 10;
    if (sleep >= 10)
        rg_task_delay(sleep / 10 * 10);
    while (rg_system_timer() < time)
        continue;
    idle_time += rg_system_timer() - start;
}

// ------------------------------------------------------------------ screen

// PICO-8's 32 colours (CC0: lexaloffle.com/pico-8.php?page=faq), as 0xRRGGBB
static const uint32_t colours[32] = {
    0x000000, 0x1d2b53, 0x7e2553, 0x008751, 0xab5236, 0x5f574f, 0xc2c3c7, 0xfff1e8,
    0xff004d, 0xffa300, 0xffec27, 0x00e436, 0x29adff, 0x83769c, 0xff77a8, 0xffccaa,
    0x291814, 0x111d35, 0x422136, 0x125359, 0x742f29, 0x49333b, 0xa28879, 0xf3ef7d,
    0xbe1250, 0xff6c24, 0xa8e72e, 0x00b54e, 0x065ab5, 0x754665, 0xff6e59, 0xff9d81,
};

static inline int colour_index(uint8_t c) // a palette entry, 0-15 or 128-143, as 0-31
{
    return (c >> 3 & 16) | (c & 15);
}

static const uint8_t *screen_memory(void)
{
    return m_memory + RG_MIN(m_memory[MEMORY_SCREEN_PHYS] << 8, 0xe000);
}

static inline int screen_pixel(const uint8_t *screen, int x, int y)
{
    const int pair = screen[y * 64 + (x >> 1)];
    return x & 1 ? pair >> 4 : pair & 15;
}

// Which pixel of the screen memory shows at x, y: the modes of 0x5f2c, as in femto8's own renderer
static void transform(int mode, int x, int y, int *sx, int *sy)
{
    *sx = x;
    *sy = y;
    switch (mode)
    {
        case 1: *sx = x / 2; break;                                 // stretched
        case 2: *sy = y / 2; break;
        case 3: *sx = x / 2; *sy = y / 2; break;
        case 5: *sx = RG_MIN(x, 127 - x); break;                    // mirrored
        case 6: *sy = RG_MIN(y, 127 - y); break;
        case 7: *sx = RG_MIN(x, 127 - x); *sy = RG_MIN(y, 127 - y); break;
        case 129: *sx = 127 - x; break;                             // flipped
        case 130: *sy = 127 - y; break;
        case 131: case 134: *sx = 127 - x; *sy = 127 - y; break;
        case 133: *sx = 127 - y; *sy = x; break;                    // turned
        case 135: *sx = y; *sy = 127 - x; break;
    }
}

// The high-colour modes of 0x5f5f, which bring in the second palette at 0x5f60
static int high_colour(const uint8_t *screen, int mode, int colour, int x, int y)
{
    const uint8_t *first = m_memory + 0x5f10, *second = m_memory + MEMORY_PALETTE_SECONDARY;
    const bool line_bit = m_memory[0x5f70 + (y >> 3)] >> (y & 7) & 1;
    if (mode == 0x10)
        return line_bit ? second[colour] : first[colour];
    if (mode == 0x20)
        return screen_pixel(screen, (x + 64) & 127, y) ? second[colour] : first[colour];
    if ((mode & 0xf0) == 0x30 && (first[colour] & 15) == (mode & 15))
        return second[((y >> 3) + line_bit) & 15];
    return first[colour];
}

static void draw_picture(uint8_t *out)
{
    const uint8_t *screen = screen_memory();
    const int mode = m_memory[MEMORY_SCREEN_TRANSFORM], high = m_memory[MEMORY_HIGH_COLOUR_MODE];

    if (mode == 0 && high == 0)
    {
        uint16_t pairs[256]; // two pixels in, two pixels out
        uint8_t colour[16];
        for (int i = 0; i < 16; i++)
            colour[i] = colour_index(m_memory[0x5f10 + i]);
        for (int i = 0; i < 256; i++)
            pairs[i] = colour[i & 15] | colour[i >> 4] << 8;
        for (int i = 0; i < 128 * 64; i++)
            ((uint16_t *)out)[i] = pairs[screen[i]];
    }
    else
    {
        for (int y = 0; y < 128; y++)
            for (int x = 0; x < 128; x++)
            {
                int sx, sy;
                transform(mode, x, y, &sx, &sy);
                out[y * 128 + x] = colour_index(high_colour(screen, high, screen_pixel(screen, sx, sy), sx, sy));
            }
    }

    // PICO-8's own menu and messages. Nearly always empty, so look at eight pixels at a time
    const uint32_t *overlay = (const uint32_t *)m_overlay_memory;
    for (int i = 0; i < 128 * 128 / 8; i++)
        for (uint32_t eight = overlay[i], j = 0; eight; eight >>= 4, j++)
            if (eight & 15)
                out[i * 8 + j] = eight & 15;
}

void p8_port_render(void)
{
    // A screen still busy with the picture before gets this one left out, so that the game isn't held up
    if (shown && !rg_display_sync(false) && ++left_out < 4)
        return;
    left_out = 0;
    rg_surface_t *update = updates[shown == updates[0]];
    draw_picture(update->data);
    shown = update;

    const int64_t start = rg_system_timer();
    rg_display_submit(shown, 0);
    idle_time += rg_system_timer() - start;
}

// ------------------------------------------------------------------ sound

static volatile bool audio_held;

static void audio_task(void *arg)
{
    enum { COUNT = 256 };
    int16_t *mono = rg_alloc(COUNT * sizeof(int16_t), MEM_FAST);
    rg_audio_sample_t *stereo = rg_alloc(COUNT * sizeof(rg_audio_sample_t), MEM_FAST);
    while (1)
    {
        if (audio_held)
        {
            // Submitting silence would keep the sound device's lock busy, and the menus need it
            rg_task_delay(10);
            continue;
        }
        p8_synth_render(mono, COUNT);
        for (int i = 0; i < COUNT; i++)
            stereo[i].left = stereo[i].right = mono[i];
        rg_audio_submit(stereo, COUNT);
    }
}

// ------------------------------------------------------------------ memory

void *p8_port_alloc_ram(size_t size)
{
    return rg_alloc(size, MEM_SLOW);
}

// Lua makes and drops thousands of small things. As many as fit go to the fast memory, first come,
// first served, which favours a cart's code and the function table; the rest go to the external one.
#ifdef ESP_PLATFORM
static size_t fast_left;

static void share_fast_memory(void)
{
    // What the sound task, the card, the display and the menus go on needing
    const size_t reserve = 44 * 1024, left = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    fast_left = left > reserve ? left - reserve : 0;
    RG_LOGI("Fast memory for Lua: %d KB of %d", (int)fast_left / 1024, (int)left / 1024);
}
#endif

void *p8_port_lua_alloc(void *ud, void *ptr, size_t old_size, size_t new_size)
{
#ifdef ESP_PLATFORM
    if (!ptr)
        old_size = 0; // Lua passes the kind of object here
    const bool fast = ptr && esp_ptr_internal(ptr);
    if (new_size == 0)
    {
        if (fast)
            fast_left += old_size + 8;
        heap_caps_free(ptr);
        return NULL;
    }
    void *new_ptr = NULL;
    const size_t back = fast ? old_size + 8 : 0;
    if (new_size <= 4096 && new_size + 8 <= fast_left + back)
    {
        new_ptr = fast ? heap_caps_realloc(ptr, new_size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)
                       : heap_caps_malloc(new_size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
        if (new_ptr)
        {
            fast_left = fast_left + back - (new_size + 8);
            if (ptr && !fast)
            {
                memcpy(new_ptr, ptr, RG_MIN(old_size, new_size));
                heap_caps_free(ptr);
            }
            return new_ptr;
        }
    }
    if (ptr && !fast)
        return heap_caps_realloc(ptr, new_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    new_ptr = heap_caps_malloc(new_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (new_ptr && ptr)
    {
        memcpy(new_ptr, ptr, RG_MIN(old_size, new_size));
        heap_caps_free(ptr);
        fast_left += back;
    }
    return new_ptr;
#else
    if (new_size == 0)
    {
        free(ptr);
        return NULL;
    }
    return realloc(ptr, new_size);
#endif
}

// ------------------------------------------------------------------ buttons and menus

static void hold_game(bool hold)
{
    if (hold)
        audio_held = true;
    rg_audio_set_mute(hold); // also empties the buffers, so that no note hangs
    audio_held = hold;
    if (hold)
        p8_flush_cartdata();
    else
    {
        rg_input_wait_for_key(RG_KEY_ALL, false, 1000);
        rg_display_force_redraw();
        if (shown)
            rg_display_submit(shown, 0);
        last_tick = rg_system_timer();
        idle_time = 0;
    }
}

static void game_menu(void)
{
    const rg_gui_option_t choices[] = {
        {0, _("Continue"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        {1, "Restart the cart", NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        {2, _("Options"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        {3, _("About"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
#ifdef RG_SLEEP_WAKE_GPIO
        {6, _("Sleep"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        {4, "Shut down", NULL, RG_DIALOG_FLAG_NORMAL, NULL},
#endif
        {5, _("Quit"), NULL, RG_DIALOG_FLAG_NORMAL, NULL},
        RG_DIALOG_END,
    };
    bool restart = false;

    hold_game(true);
    switch (rg_gui_dialog("PICO-8", choices, 0))
    {
        case 1: restart = true; break;
        case 2: rg_gui_options_menu(); break;
        case 3: rg_gui_about_menu(); break;
#ifdef RG_SLEEP_WAKE_GPIO
        case 6: rg_system_sleep(); break;
        case 4: rg_system_shutdown(); break;
#endif
        case 5: rg_system_exit(); break;
    }
    hold_game(false);
    if (restart && p8_is_cart_running())
        p8_restart(); // leaves by longjmp
}

static uint32_t read_pad(void)
{
    const uint32_t pad = rg_input_read_gamepad();
    if (pad & RG_KEY_MENU)
        game_menu();
    else if (pad & RG_KEY_OPTION)
    {
        hold_game(true);
        rg_gui_options_menu();
        hold_game(false);
    }
    else
        return pad;
    return 0;
}

uint16_t p8_port_buttons(void)
{
    const uint32_t pad = read_pad();
    const uint32_t o = swap_buttons ? RG_KEY_B : RG_KEY_A, x = swap_buttons ? RG_KEY_A : RG_KEY_B;
    return (pad & RG_KEY_LEFT ? BUTTON_MASK_LEFT : 0) | (pad & RG_KEY_RIGHT ? BUTTON_MASK_RIGHT : 0) |
           (pad & RG_KEY_UP ? BUTTON_MASK_UP : 0) | (pad & RG_KEY_DOWN ? BUTTON_MASK_DOWN : 0) |
           (pad & o ? BUTTON_MASK_ACTION1 : 0) | (pad & x ? BUTTON_MASK_ACTION2 : 0) |
           (pad & RG_KEY_START ? BUTTON_MASK_PAUSE : 0);
}

void p8_port_pump(void)
{
    // A cart that calculates for seconds sends no pictures, but the system expects a sign of life,
    // and MENU has to work even when a cart never comes back
    if (rg_system_timer() - last_tick > 250000)
    {
        p8_port_tick();
        read_pad();
    }
}

static rg_gui_event_t swap_cb(rg_gui_option_t *option, rg_gui_event_t event)
{
    if (event == RG_DIALOG_PREV || event == RG_DIALOG_NEXT)
    {
        swap_buttons = !swap_buttons;
        rg_settings_set_number(NS_APP, SETTING_SWAP, swap_buttons);
    }
    strcpy(option->value, swap_buttons ? "A = X, B = O" : "A = O, B = X");
    return RG_DIALOG_VOID;
}

static void options_handler(rg_gui_option_t *dest)
{
    *dest++ = (rg_gui_option_t){0, "Buttons", "-", RG_DIALOG_FLAG_NORMAL, &swap_cb};
    *dest++ = (rg_gui_option_t)RG_DIALOG_END;
}

static bool screenshot_handler(const char *filename, int width, int height)
{
    return shown && rg_surface_save_image_file(shown, filename, width, height);
}

static void event_handler(int event, void *arg)
{
    if (event == RG_EVENT_REDRAW && shown)
        rg_display_submit(shown, 0);
    else if (event == RG_EVENT_SHUTDOWN)
    {
        audio_held = true;
        p8_close_cartdata();
    }
}

// ------------------------------------------------------------------ start

uintptr_t p8_stack_limit;

static void engine_task(void *arg)
{
#ifdef ESP_PLATFORM
    p8_stack_limit = (uintptr_t)pxTaskGetStackStart(NULL) + 5 * 1024; // the rest is for the error itself
#endif
    char message[160] = "";

#ifdef ESP_PLATFORM
    share_fast_memory();
#endif

    if (p8_init() != 0)
        strcpy(message, "Not enough memory.");
    else
    {
        // Without it the game still plays, but silent
        if (!rg_task_create("p8_sound", &audio_task, NULL, 4096, RG_TASK_PRIORITY_2, 1))
            RG_LOGE("No memory for the sound task\n");
        if (p8_load(app->romPath, NULL, NULL, NULL) != 0)
            strcpy(message, "This file is not a PICO-8 cart,\nor it is damaged.");
        else if (p8_run() != 0)
        {
            const char *kind = NULL;
            char detail[100] = "";
            int line = 0;
            lua_print_error();
            lua_get_error(&kind, detail, sizeof(detail), NULL, &line);
            snprintf(message, sizeof(message), "The cart stopped: %s, line %d. %s", kind ? kind : "error", line, detail);
        }
    }
#ifdef P8_TEST_EXIT
    exit(message[0] != 0);
#endif
    if (message[0])
    {
        RG_LOGE("%s", message);
        hold_game(true);
        rg_gui_alert("PICO-8", message);
    }
    rg_system_exit();
    while (1)
        rg_task_delay(1000);
}

#ifdef ESP_PLATFORM
static void *held;

void pico8_hold_memory(const char *configNs)
{
    // A little more than the stack, or the allocator may pass over the piece when it looks for one
    if (strcmp(configNs, "pico8") == 0)
        held = heap_caps_malloc(P8_STACK + 2048, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}
#endif

void pico8_main(void)
{
    const rg_handlers_t handlers = {
        .screenshot = &screenshot_handler,
        .event = &event_handler,
        .options = &options_handler,
    };
    app = rg_system_reinit(SAMPLE_RATE, &handlers, NULL);
    rg_system_set_tick_rate(30);
    app->frameskip = -1; // the player leaves out drawing by itself
    swap_buttons = rg_settings_get_number(NS_APP, SETTING_SWAP, 0);

    rg_storage_mkdir(SAVE_DIR);

#ifdef P8_SELFTEST
    p8_selftest_start();
#endif
    // In the external memory: the kit's fast one is short, and the game's stack and Lua need it more
    for (int i = 0; i < 2; i++)
    {
        updates[i] = rg_surface_create(P8_WIDTH, P8_HEIGHT, RG_PIXEL_PAL565_BE, MEM_SLOW);
        for (int c = 0; c < 32; c++)
        {
            const uint32_t rgb = colours[c];
            const uint16_t colour = (rgb >> 8 & 0xf800) | (rgb >> 5 & 0x07e0) | (rgb >> 3 & 0x001f);
            updates[i]->palette[c] = colour >> 8 | colour << 8;
        }
    }

    last_tick = rg_system_timer();
#ifdef ESP_PLATFORM
    // The buffers and files go to the external memory. What is left of the fast one, past what the
    // task, the card and the display want, is Lua's.
    // The stack goes where pico8_hold_memory() kept a piece free for it
    heap_caps_malloc_extmem_enable(0);
    RG_LOGI("Largest free piece %d KB, and %d KB held for the stack\n",
            (int)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024,
            held ? (P8_STACK + 2048) / 1024 : 0);
    free(held);
    if (!rg_task_create("pico8", &engine_task, NULL, P8_STACK, RG_TASK_PRIORITY_1, 0))
    {
        rg_gui_alert("PICO-8", "Not enough memory\nto start this game.");
        rg_system_exit();
    }
    while (1)
        rg_task_delay(60000);
#else
    engine_task(NULL);
#endif
}
