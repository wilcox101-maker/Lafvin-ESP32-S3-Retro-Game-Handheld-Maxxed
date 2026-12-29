#pragma once
// Finds the ROM files and puts a game file into the C64 (shared by the app and the PC test).
#include <string>
#include "Prefs.h"
class C64;

// Looks in a folder for the user's ROM files, by a word in the name and the exact size:
// kernal (8192), basic (8192), char (4096) and, optional, 1541 (16384).
bool c64_find_roms(const char *folder, ROMPaths &roms, std::string &missing);

// Sets ThePrefs for a game file, before the C64 is made. path "" = just BASIC.
// true_drive: run the 1541's own processor and ROM. Returns false with a reason.
bool c64_insert(const std::string &path, bool true_drive, std::string &error);

// Call before every frame: starts the game by hand when the ROMs are not Commodore's.
void c64_media_frame(C64 *c64, int frame);

// Restarts the inserted game from power-up.
void c64_restart(C64 *c64);

// The same file again with another drive setting, or the next disk of the same game.
bool c64_reinsert(C64 *c64, bool true_drive, std::string &error);
void c64_change_disk(C64 *c64, const std::string &path);
// Another tape, or the same one again: from its start, with PLAY pressed.
void c64_change_tape(C64 *c64, const std::string &path);

void c64_set_sid(C64 *c64, int sid_type);

// A saved state was loaded: nothing is left to be started.
void c64_media_resumed();
