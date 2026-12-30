#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Card access for USB drive mode: tries again when the card refuses, and tells the caller when it can't be done.
// No ESP-IDF in here, so that tools/tests/test_usbcard.c can run it on a PC with a card that fails on purpose.

#define USBCARD_TRIES 5
#define USBCARD_GIVE_UP_MS 15000 // Windows waits 60 seconds for a drive (Disk\TimeOutValue)

typedef struct
{
    // 0 when all sectors were moved
    int (*move)(bool write, uint32_t sector, void *data, size_t count);
    // Ends a transfer the card may think is still going on
    void (*stop)(void);
    // Starts the card from scratch, as after power-on. true when it answers
    bool (*restart)(void);
    void (*wait)(int ms);
    int64_t (*now_ms)(void);
} usbcard_ops_t;

typedef struct
{
    uint32_t repeated; // tries that failed
    uint32_t restarts;
    uint32_t lost;     // transfers given up, the PC was told
    int last_error;
} usbcard_stats_t;

extern volatile usbcard_stats_t usbcard_stats;

bool usbcard_move(const usbcard_ops_t *ops, bool write, uint32_t sector, void *data, size_t count);
