#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// All settings in one file on the card. It holds what is in the config folder (settings, favourites, recent games,
// the Wi-Fi password), except boot.json, which only says what is to start next.
//
// File: "RGSETBK1", version[32], time, number of files; then for each file its name with a closing zero, its size and
// its bytes; last the CRC32 of everything before. Numbers are 32 bits, little-endian.

typedef struct
{
    char version[33]; // of the firmware that made it
    uint32_t time;
    int files;
    bool wifi; // holds the Wi-Fi settings, so the password too
} rg_backup_info_t;

// Each returns NULL when it worked, otherwise the reason as a sentence.

// The new file is written beside the old one, read back and only then put in its place.
const char *rg_backup_make(const char *path, const char *config_dir, const char *version, uint32_t time);
// Reads the whole file. info may be NULL.
const char *rg_backup_check(const char *path, rg_backup_info_t *info);
// Nothing is touched before the whole backup was found good and the settings of now are in undo_path (which may be
// the same file as path, then the two change places). Files that are not in the backup are deleted.
const char *rg_backup_restore(const char *path, const char *config_dir, const char *undo_path, const char *version, uint32_t time);
