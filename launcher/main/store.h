#pragma once

#include "extras.h"

void store_init(void); // adds the Apps tab, if this kit has the slot for extra apps

// Installed apps, for the tabs of the games they play. NULL behind the last one.
const extra_t *store_get_installed(int index);
void store_start_app(const char *id, const char *game); // game: a path, or NULL. Returns only if it did not start

// Everything store_start_app does up to the restart. NULL when the app starts next, otherwise the reason.
const char *store_prepare_app(const char *id, const char *game);
// Read a list from an address (NULL: the one on the card or the built-in ones), and install an app that is in the list. NULL when it worked, otherwise the reason.
const char *store_fetch_list(const char *url, int *count);
const char *store_fetch_app(const char *id);

// Reads an address into a file, at most max bytes. NULL when all of it arrived, otherwise the reason (missing: for a 404).
const char *store_download(const char *url, const char *path, uint32_t max, const char *what, const char *missing);

void store_selftest(void); // STORETEST=1 builds only
