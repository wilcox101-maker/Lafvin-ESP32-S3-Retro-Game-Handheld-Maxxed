#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Extra apps: programs of their own that are not part of this firmware. They stay on the card and one at a time is
// copied to the "extra" slot in flash when it is started. See docs/lafvin/apps.md.

#define EXTRAS_PARTITION  "extra"
#define EXTRAS_KIT        "lafvin-retro-game" // the "kit" a list must name, and an app must carry
#define EXTRAS_MAX        32
#define EXTRAS_LIST_MAX   (64 * 1024)         // bytes in a list

typedef struct
{
    char id[16];         // file name on the card: a-z, 0-9 and -
    char name[32];
    char version[16];
    char about[200];
    char licence[64];
    char source[160];    // where its source code is
    char download[256];
    char sha256[65];
    uint32_t size;
    char folder[16];     // the games it plays are in roms/<folder>; empty for an app without games
    char extensions[32];
} extra_t;

typedef void (*extras_progress_cb_t)(const char *what, int percent);

typedef struct
{
    uint32_t state[8];
    uint64_t length;
    uint8_t block[64];
} extras_sha256_t;

void extras_sha256_init(extras_sha256_t *s);
void extras_sha256_add(extras_sha256_t *s, const void *data, size_t size);
void extras_sha256_end(extras_sha256_t *s, uint8_t digest[32]);

// Reads a store list. Entries that break a rule are left out. Returns how many are good, or -1 with the reason.
int extras_parse_list(const char *json, extra_t *out, int max, uint32_t slot_size, const char **error);

// The number of a signed list, which goes up with every new one. 0 when it has none.
uint32_t extras_list_number(const char *json);

// The other way round, for the note that is kept beside an installed app. The result is freed by the caller.
char *extras_make_list(const extra_t *app);

// Checks the whole file. NULL when it is what the entry says and can run from the slot, otherwise the reason.
const char *extras_check_file(const char *path, const extra_t *app, uint32_t slot_size, extras_progress_cb_t progress);

// Copies a checked file to the slot, unless it is there already. The first sector goes last, so a copy cut short by
// a power loss never looks like an app. NULL when the slot holds the app, otherwise the reason.
const char *extras_fill_slot(const char *path, extras_progress_cb_t progress);

// Above 0 when version a is newer than b, below 0 when it is older. Numbers count as numbers, so 1.10 is newer than 1.9;
// what follows a dash comes before the plain version, so 1.2-beta is older than 1.2.
int extras_version_compare(const char *a, const char *b);
