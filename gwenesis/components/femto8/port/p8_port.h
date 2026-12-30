// What the player asks of the machine it runs on. femto8's sources include this through p8_emu.h.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as femto8's own (../LICENSE).
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

int64_t p8_port_timer(void);               // microseconds
void p8_port_wait_until(int64_t time);     // on the same clock
unsigned p8_port_frame_time(unsigned fps); // microseconds a frame lasts, by the kit's Speed setting too
void p8_port_tick(void);                   // a frame is over, drawn or not
void p8_port_render(void);                 // shows PICO-8's screen memory and the overlay
uint16_t p8_port_buttons(void);            // BUTTON_MASK_*; also where the MENU button is looked at
void p8_port_pump(void);                   // called now and then while a cart calculates
void *p8_port_alloc_ram(size_t size);      // PICO-8's 64 KB, in fast memory if there is enough
void *p8_port_lua_alloc(void *ud, void *ptr, size_t old_size, size_t new_size);

void p8_synth_render(int16_t *mono, int count);  // p8_synth.c; 22050 Hz
