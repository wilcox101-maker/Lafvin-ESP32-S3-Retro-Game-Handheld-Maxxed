// What the app (main.c) and the engine's platform files share.
// GPL-2.0-or-later
#pragma once
#include <stdbool.h>
#include <stdint.h>

// qk_system.c
void quake_run(void);                               // starts the engine, never returns
bool quake_save_to(const char *filename);           // the running level, into a file of its own
bool quake_load_from(const char *filename);
void quake_restart_level(void);
void quake_new_game(void);
void quake_shutdown(void);                          // writes the settings

// qk_video.c
void qk_video_init(void);
void qk_video_wait(void);                           // until the frame being sent is on the panel
void qk_video_redraw(void);                         // sends the last frame again (menus drew over it)
const uint16_t *qk_video_palette(void);
void qk_video_copy(uint8_t *dest);                  // last frame, 320x200, 8 bit


// esp_extmem.c: the game data and the save files
int extMemInit(const char *pakPath, const char *savePath);
const char *extMemError(void);
void extMemCommit(void);                            // writes the pending slot to the card
void extMemRedirect(const char *filename);          // the last save slot lives in this file (NULL: back to normal)
bool extMemCommitFailed(void);
uint32_t qk_build_stamp(void);                      // differs between builds and between PAK files
#define QK_STATE_SLOT 7                             // engine save slot that extMemRedirect() replaces
