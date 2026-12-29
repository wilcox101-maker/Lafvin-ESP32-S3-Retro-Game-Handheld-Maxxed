// Tyrian's music chip. OpenTyrian's own AdLib emulator computes in double precision, which the
// ESP32-S3 has no hardware for; Doom's (DOSBox's integer "DBOPL", GPL-2-or-later) is already in this
// app and already keeps up on the kit, so Tyrian plays through that one.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0-or-later.
#include <stdint.h>
#include <string.h>
#include "dbopl.h"
#include "tyr_opl.h"

#ifdef ESP_PLATFORM
#include <esp_attr.h>
#else
#define EXT_RAM_BSS_ATTR
#endif

#define BLOCK 64

static EXT_RAM_BSS_ATTR Chip chip;

void tyr_opl_init(int sample_rate)
{
    DBOPL_InitTables();
    Chip__Chip(&chip);
    Chip__Setup(&chip, sample_rate);
}

void tyr_opl_write(unsigned reg, uint8_t value)
{
    Chip__WriteReg(&chip, reg, value);
}

void tyr_opl_update(int16_t *samples, int count)
{
    while (count > 0)
    {
        int32_t block[BLOCK];
        int n = count < BLOCK ? count : BLOCK;
        Chip__GenerateBlock2(&chip, n, (Bit32s *)block);
        for (int i = 0; i < n; i++)
        {
            int32_t s = block[i];
            *samples++ = s > 32767 ? 32767 : s < -32768 ? -32768 : s;
        }
        count -= n;
    }
}
