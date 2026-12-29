#pragma once
// The words a Full Tilt! table shows come from the player's own copy of the game: the string table inside the
// table's program file (DRAGON.EXE, PIRATES.EXE), read when the table is opened. None of them are in this repository.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as the engine (see LICENSE).
#include <string>

namespace ft_text
{
	// Reads the string table of a 16-bit Windows program. Returns how many strings were found (0: none, the table
	// then plays without messages).
	int load(const std::string& exePath);
	void unload();
	// The string with this number, or "" when it is not there. "%ld" in it is replaced by "number".
	const char* get(int id, long number = 0);
}
