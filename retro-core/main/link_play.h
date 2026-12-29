#pragma once
// Two kits playing one game: finding the other kit, the messages on the screen, and swapping the buttons.
// Built only with RG_LINK=ble or RG_LINK=serial in the environment (see docs/lafvin/link.md).

#include <stdbool.h>
#include <stdint.h>

#ifdef RG_LINK
// Restarts into the running game as a two-player game. Nothing of the current game is kept.
void link_play_restart(void);
// True after such a restart
bool link_play_wanted(void);
// Looks for the other kit; the player can give up, which leads back to the launcher.
// game: checksum of what must be the same on both kits.
void link_play_connect(uint32_t game);
// Once per frame. Waits for the other kit's buttons if it must; both[0] is player 1.
// When the link ends it says why and goes back to the launcher.
void link_play_pads(uint16_t own, uint16_t both[2]);
// After each frame: a checksum of the console's memory
void link_play_check(uint32_t hash);
// MENU was pressed: asks whether to leave, while the other kit is kept waiting
void link_play_menu(void);
#endif
