#pragma once

#include <stddef.h>

// Lends the static data of every emulator except the arcade to the heap, as internal RAM. Returns the size of the
// largest block it added, 0 if there is none. After this only a restart may lead to another emulator: that is how
// Retro-Go changes app anyway (rg_system_switch_app), and start-up code clears all static data.
// It is safe for the arcade only, which is not in the list. If one of the listed emulators should borrow too, its own
// block must be skipped: each emulator has its own start and end symbols for that.
size_t borrow_emulator_memory(void);
