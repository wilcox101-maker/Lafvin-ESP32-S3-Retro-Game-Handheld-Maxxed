#pragma once

#include "extras.h"

void store_init(void); // adds the Apps tab, if this kit has the slot for extra apps

// Installed apps, for the tabs of the games they play. NULL behind the last one.
const extra_t *store_get_installed(int index);
void store_start_app(const char *id, const char *game); // game: a path, or NULL. Returns only if it did not start

// Everything store_start_app does up to the restart. NULL when the app starts next, otherwise the reason.
const char *store_prepare_app(const char *id, const char *game);
void store_selftest(void); // STORETEST=1 builds only
