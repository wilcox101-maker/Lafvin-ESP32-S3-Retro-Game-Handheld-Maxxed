#pragma once

#include <stdbool.h>

// Moves a running emulator's code and tables from the flash to the PSRAM.
//
// Both sit behind the same caches, but a miss costs far more in the flash: it answers over four data lines, the
// PSRAM over eight, on both edges of the same 80 MHz clock. And while the flash answers, the PSRAM can't, because the
// chip has one bus for the two. An emulator that is larger than the 32 KB instruction cache misses all the time.
//
// ESP-IDF can do this for the whole program at start (CONFIG_SPIRAM_FETCH_INSTRUCTIONS). That would take 1.6 MB from
// every emulator, also from the ones that fit in the cache. Here only the pages of 64 KB that hold the given range are
// copied, and the addresses stay the same.
//
// Returns false, with everything as it was, when there is no memory for it.
bool fast_code_add(const char *name, const void *start, const void *end);

// For measuring: false reads from the flash again, true from the copies.
void fast_code_use(bool copies);
