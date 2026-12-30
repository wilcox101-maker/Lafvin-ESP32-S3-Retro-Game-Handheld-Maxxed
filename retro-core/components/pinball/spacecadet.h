// Space Cadet pinball: what the firmware (main_pinball.c) and the PC test call.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Button bits for pin_frame()
#define PIN_KEY_LEFT        1  // Left flipper
#define PIN_KEY_RIGHT       2  // Right flipper
#define PIN_KEY_PLUNGER     4  // Hold to pull, let go to launch
#define PIN_KEY_NUDGE_LEFT  8  // Bump the table from the left
#define PIN_KEY_NUDGE_RIGHT 16 // Bump the table from the right
#define PIN_KEY_NUDGE_UP    32 // Bump the table from below

// The game draws 600x416; pin_scale() fits that on the kit's 320x240 screen
#define PIN_OUT_WIDTH  320
#define PIN_OUT_HEIGHT 240

// Loads the game. "folder" is the table file picked (PINBALL.DAT, or Full Tilt! Pinball's CADET.DAT), or the
// folder that holds one, ending in a slash. Returns NULL, or what went wrong.
const char *pin_init(const char *folder, int sample_rate);
void pin_new_game(void);
// The START button: pause or carry on during a game, a new game once the last ball is lost
void pin_start(void);
// One step of the game: buttons held now, and the time since the last step in milliseconds
void pin_frame(uint32_t buttons, float ms);
// The picture as palette indexes, and its 256 colours as 0x00RRGGBB
const uint8_t *pin_picture(int *width, int *height);
const uint32_t *pin_palette(void);
// The picture made smaller by blending neighbours, as 320x240 RGB565 with the bytes swapped (the kit screen's order)
void pin_scale(uint16_t *out);
// Saves the game exactly as it stands, and puts it back. Loading either works or leaves the running game alone.
bool pin_save_state(const char *filename);
enum
{
    PIN_LOAD_DONE = 0,
    PIN_LOAD_MISSING, // No such file
    PIN_LOAD_DAMAGED, // Not a whole save file
    PIN_LOAD_OTHER,   // From another table, or from a firmware whose parts differ
};
int pin_load_state(const char *filename);
// The next samples of the sound effects, mono
void pin_audio(int16_t *out, int count);
// True if any of the game's sound files were found
bool pin_has_sound(void);
// Music (the game's PINBALL.MID played by a small synthesizer): found, and on or off
bool pin_has_music(void);
void pin_music_enable(bool on);

// The five best scores, best first; 0 where there is none yet. A score that earns a place goes in when its game
// ends, and pin_high_scores_changed() then says so once. pin_set_high_score() puts back what the machine kept.
int pin_high_score(int place);
void pin_set_high_score(int place, int score);
bool pin_high_scores_changed(void);

// The machine provides this. Shows the message and does not come back.
void pin_fatal(const char *message);

#ifdef __cplusplus
}
#endif
