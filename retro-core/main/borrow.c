// Lends idle static memory to the emulator that runs.
// All emulators in retro-core are linked together, and each one's static data takes internal RAM although only one of
// them runs between two restarts. Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0.
#include "shared.h"
#include "borrow.h"

#ifdef CONFIG_IDF_TARGET_ESP32S3
#include <esp_heap_caps_init.h>

// Made by the linker from borrow.lf
#define EACH_EMULATOR(X) X(nes) X(gb) X(pce) X(gw) X(lynx) X(sms) X(snes) X(pinball) X(winpin)
#define DECLARE(name) extern uint8_t _emulator_##name##_start[], _emulator_##name##_end[];
#define RANGE(name) {_emulator_##name##_start, _emulator_##name##_end},
EACH_EMULATOR(DECLARE)

size_t borrow_emulator_memory(void)
{
    struct { uint8_t *start, *end; } r[] = {EACH_EMULATOR(RANGE)}, swap;
    const int count = sizeof(r) / sizeof(r[0]);
    size_t largest = 0, total = 0;

    static bool done;
    if (done) // The heap refuses the same block twice, but it would have been written to by then
        return 0;
    done = true;

    for (int i = 1; i < count; i++) // By address
        for (int j = i; j > 0 && r[j].start < r[j - 1].start; j--)
            swap = r[j], r[j] = r[j - 1], r[j - 1] = swap;

    for (int i = 0, next; i < count; i = next)
    {
        // Blocks that touch are lent as one, so that a picture buffer fits. If anything sits between two blocks they
        // are lent apart.
        uint8_t *end = r[i].end;
        for (next = i + 1; next < count && r[next].start == end; next++)
            end = r[next].end;
        size_t size = end - r[i].start;
        if (size < 1024 || heap_caps_add_region((intptr_t)r[i].start, (intptr_t)end) != ESP_OK)
            continue;
        total += size;
        largest = RG_MAX(largest, size);
    }
    RG_LOGI("Borrowed %d bytes of internal RAM from idle emulators, largest block %d", (int)total, (int)largest);
    return largest;
}
#else
size_t borrow_emulator_memory(void)
{
    return 0;
}
#endif
