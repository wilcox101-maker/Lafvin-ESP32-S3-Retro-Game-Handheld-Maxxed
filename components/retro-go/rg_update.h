#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Installing a retro-go .img file (made by tools/mkfw.py) from storage, one app partition at a
// time. An app cannot overwrite the partition it runs from, so the work is split in two:
// the launcher refreshes the "updater" partition, then the updater app writes everything else.

typedef enum
{
    RG_UPDATE_NOT_CHECKED, // this build has no keys, or this app leaves it to the updater
    RG_UPDATE_NOT_SIGNED,
    RG_UPDATE_SIGNED,      // by the owner's key
} rg_update_signature_t;

typedef struct
{
    char name[29];
    char version[29];
    char target[29];
    uint32_t timestamp;
    uint32_t crc32;
    rg_update_signature_t signature;
} rg_update_info_t;

typedef void (*rg_update_progress_cb_t)(const char *label, int percent);

// Reads only the end of the file, for a list. info is filled in as far as it is known.
const char *rg_update_read_info(const char *path, const char *target, rg_update_info_t *info);

// Checks the whole file: footer, target name, CRC32, signature (one that is there must be right), and that its partition table is the one in
// this device's flash. Returns NULL when the image may be installed, otherwise the reason.
const char *rg_update_check_image(const char *path, const char *target, rg_update_info_t *info,
                                  rg_update_progress_cb_t progress);

// Writes app partitions from the image into flash and reads each one back.
// only_label: write just this partition (NULL = all). skip_label: leave this one alone (NULL = none).
// Blocks that already hold the right bytes are not erased, so a run cut short by a power loss
// can simply be repeated. Returns NULL on success, otherwise the reason.
const char *rg_update_write_apps(const char *path, const char *only_label, const char *skip_label,
                                 rg_update_progress_cb_t progress);
