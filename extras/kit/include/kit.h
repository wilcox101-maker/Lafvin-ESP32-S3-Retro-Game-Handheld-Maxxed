// Starter code for extra apps on the LAFVIN Retro Game Kit. MIT licence, see extras/LICENCE.txt.
// Written for this project from ESP-IDF's documentation and the kit's pin table. It contains no Retro-Go code, and
// must not: an app may carry a licence that does not go together with the GPL.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The app's own start, called once the kit is ready. Returning from it goes back to the launcher.
// Before anything else runs, kit_boot.c has already made the launcher the next app to start.
void kit_main(void);

const char *kit_file(void);        // the file picked in the launcher, "" if none
void kit_exit(void);               // back to the launcher
bool kit_card_ready(void);         // the card is at /sd
void *kit_card(void);              // ESP-IDF's sdmmc_card_t of it, NULL without a card

// Screen: 320x240, 16 bits a pixel (5 red, 6 green, 5 blue) in the processor's own byte order
#define KIT_WIDTH  320
#define KIT_HEIGHT 240
#define KIT_RGB(r, g, b) ((uint16_t)(((r) >> 3) << 11 | ((g) >> 2) << 5 | (b) >> 3))
void kit_show(const uint16_t *pixels, int stride, int x, int y, int width, int height); // stride in pixels

// Drawing into a full-screen picture
void kit_fill(uint16_t *screen, int x, int y, int width, int height, uint16_t color);
int kit_text(uint16_t *screen, int x, int y, int scale, uint16_t color, const char *text); // returns the x behind it

enum
{
    KIT_UP = 1 << 0, KIT_DOWN = 1 << 1, KIT_LEFT = 1 << 2, KIT_RIGHT = 1 << 3, KIT_A = 1 << 4, KIT_B = 1 << 5,
    KIT_START = 1 << 6, KIT_SELECT = 1 << 7, KIT_MENU = 1 << 8, KIT_OPTION = 1 << 9,
};
uint32_t kit_buttons(void);        // held now

// Sound: 16 bits, stereo, left first. kit_sound waits while the buffer is full, which can pace a game.
bool kit_sound_start(int rate);
void kit_sound(const int16_t *samples, size_t frames, int volume); // volume 0 to 100
