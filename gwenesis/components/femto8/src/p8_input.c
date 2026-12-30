/**
 * Copyright (C) 2026 Chris January, Ben Baker, and contributors
 */

#include <string.h>

#include "p8_emu.h"
#include "p8_input.h"



#define DEFAULT_AUTO_REPEAT_DELAY_MS (DEFAULT_AUTO_REPEAT_DELAY * 1000 / 30)
#define DEFAULT_AUTO_REPEAT_INTERVAL_MS (DEFAULT_AUTO_REPEAT_INTERVAL * 1000 / 30)

int16_t m_mouse_x, m_mouse_y;
int16_t mouse_x4, mouse_y4;
int16_t m_mouse_xrel, m_mouse_yrel;
uint8_t m_mouse_buttons, m_mouse_buttonsp;
int8_t m_mouse_wheel;
unsigned m_mouse_keymod;
static uint8_t m_mouse_click_buttons;
static int16_t m_mouse_click_x;
static int16_t m_mouse_click_y;
static unsigned m_mouse_click_mod;

#define MAX_KEY_EVENTS 8

struct key_event {
    unsigned scancode;
    unsigned keymod;
    uint8_t ch;
};

static int m_key_queue_write_index = 0;
static int m_key_queue_read_index  = 0;
static struct key_event m_key_queue_buffer[MAX_KEY_EVENTS];
bool m_scancodes[NUM_SCANCODES];

uint16_t m_buttons[PLAYER_COUNT];
uint16_t m_buttonsp[PLAYER_COUNT];
uint16_t m_buttons_suppressed[PLAYER_COUNT];
static uint16_t m_button_first_repeat[PLAYER_COUNT];
static unsigned m_button_down_time[PLAYER_COUNT][BUTTON_INTERNAL_COUNT];

static bool m_prev_pointer_lock;


bool p8_is_key_down(unsigned scancode)
{
    if (scancode >= NUM_SCANCODES)
        return false;
    return m_scancodes[scancode];
}

static bool is_modifier(unsigned sdl2_sc)
{
    switch (sdl2_sc) {
        case 225:
        case 229:
        case 224:
        case 228:
        case 226:
        case 230:
        case 227:
        case 231:
            return true;
        default:
            return false;
    }
}

static void clear_input_queue(void)
{
    m_key_queue_read_index = m_key_queue_write_index;
    m_mouse_click_buttons = 0;
    m_mouse_click_x = 0;
    m_mouse_click_y = 0;
    m_mouse_click_mod = 0;
}

static void queue_keypress(unsigned scancode, uint8_t keychar, unsigned mod)
{
    if (is_modifier(scancode))
        return;
    if ((m_key_queue_write_index + 1) % MAX_KEY_EVENTS == m_key_queue_read_index)
    {
       // buffer is full, avoid overflow
       return;
    }
    m_key_queue_buffer[m_key_queue_write_index].scancode = scancode;
    m_key_queue_buffer[m_key_queue_write_index].ch = keychar;
    m_key_queue_buffer[m_key_queue_write_index].keymod = mod;
    m_key_queue_write_index = (m_key_queue_write_index + 1) % MAX_KEY_EVENTS;
}

static void queue_mouse_click(int buttons, int x, int y, unsigned mod)
{
    m_mouse_click_buttons = buttons;
    m_mouse_click_x = x;
    m_mouse_click_y = y;
    m_mouse_click_mod = mod;
}

bool p8_get_next_keypress(unsigned *scancode, uint8_t *keychar, unsigned *mod)
{
    if (m_key_queue_read_index == m_key_queue_write_index) {
       // buffer is empty
       return false;
    }

    if (scancode) *scancode = m_key_queue_buffer[m_key_queue_read_index].scancode;
    if (keychar) *keychar = m_key_queue_buffer[m_key_queue_read_index].ch;
    if (mod) *mod = m_key_queue_buffer[m_key_queue_read_index].keymod;
    m_key_queue_read_index = (m_key_queue_read_index + 1) % MAX_KEY_EVENTS;
    return true;
}

bool p8_get_next_mouse_click(int *x, int *y, int *button, unsigned *mod)
{
    bool has_click = (m_mouse_click_buttons != 0);

    if (x) *x = m_mouse_click_x;
    if (y) *y = m_mouse_click_y;
    if (button) *button = m_mouse_click_buttons;

    m_mouse_click_x = 0;
    m_mouse_click_y = 0;
    m_mouse_click_buttons = 0;

    return has_click;
}

bool p8_has_pending_keypress(void)
{
    return m_key_queue_read_index != m_key_queue_write_index;
}

void p8_init_input(void)
{
    p8_reset_input();
}

void p8_pump_events(void)
{
    p8_port_pump();
}

void p8_reset_input()
{
    for (unsigned p=0;p<2;++p) {
        m_buttons_suppressed[p] |= m_buttons[p];
        m_buttons[p] = 0;
        for (unsigned i=0;i<BUTTON_INTERNAL_COUNT;++i) {
            m_button_down_time[p][i] = UINT_MAX;
        }
        m_button_first_repeat[p] = 0;
    }
    // Reset key queue
    m_key_queue_read_index = 0;
    m_key_queue_write_index = 0;
}

void p8_update_input()
{
    bool pointer_lock = (m_memory[MEMORY_DEVKIT_MODE] & 0x4) != 0;
    if (pointer_lock != m_prev_pointer_lock) {
        m_prev_pointer_lock  = pointer_lock;
    }

    clear_input_queue();


    uint16_t mask = p8_port_buttons();

    // Apply suppression: clear any bits that are in m_buttons_suppressed
    m_buttons[0] = mask & ~m_buttons_suppressed[0];
    m_memory[MEMORY_BUTTON_STATE] = m_buttons[0] & 0xff;

    // Track which suppressed buttons are now released
    m_buttons_suppressed[0] &= mask;

    uint8_t delay = m_memory[MEMORY_AUTO_REPEAT_DELAY];
    if (delay == 0)
        delay = DEFAULT_AUTO_REPEAT_DELAY;
    uint8_t interval = m_memory[MEMORY_AUTO_REPEAT_INTERVAL];
    if (interval == 0)
        interval = DEFAULT_AUTO_REPEAT_INTERVAL;
    for (unsigned p=0;p<PLAYER_COUNT;++p) {
        m_buttonsp[p] = 0;
        for (unsigned i=0;i<BUTTON_INTERNAL_COUNT;++i) {
            if (m_buttons[p] & (1 << i)) {
                if (m_button_down_time[p][i] == UINT_MAX) {
                    // ignore buttons pressed at startup
                } else if (!m_button_down_time[p][i]) {
                    m_button_down_time[p][i] = m_frames;
                    m_buttonsp[p] |= 1 << i;
                } else if (i < BUTTON_REPEAT_COUNT) {
                    if (delay != 255 && !(m_button_first_repeat[p] & (1 << i)) && m_frames - m_button_down_time[p][i] >= delay) {
                        m_button_down_time[p][i] = m_frames;
                        m_button_first_repeat[p] |= 1 << i;
                        m_buttonsp[p] |= 1 << i;
                    } else if ((m_button_first_repeat[p] & (1 << i)) && m_frames - m_button_down_time[p][i] >= interval) {
                        m_button_down_time[p][i] = m_frames;
                        m_buttonsp[p] |= 1 << i;
                    }
                }
            } else  {
                if (m_button_down_time[p][i]) {
                    m_button_down_time[p][i] = 0;
                    m_button_first_repeat[p] &= ~(1 << i);
                }
            }
        }
    }
}
