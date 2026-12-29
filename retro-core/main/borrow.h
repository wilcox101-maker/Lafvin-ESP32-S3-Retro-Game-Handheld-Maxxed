#pragma once

#include <stddef.h>

// Lends the static data of every emulator except the running one to the heap, as internal RAM. `running` is its name in
// borrow.lf ("nes"), or NULL for the arcade, which is not listed there. Returns the size of the largest block it added,
// 0 if there is none. After this only a restart may lead to another emulator: that is how Retro-Go changes app anyway
// (rg_system_switch_app), and start-up code clears all static data.
// With a running emulator named, malloc() also turns to the PSRAM first for blocks of 16 KB and more, so that the loan is
// left for what needs internal RAM.
size_t borrow_emulator_memory(const char *running);
