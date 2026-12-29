// Lends idle static memory to the emulator that runs.
// All emulators in retro-core are linked together, and each one's static data takes internal RAM although only one of
// them runs between two restarts. Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0.
#include "shared.h"
#include "borrow.h"

#ifdef CONFIG_IDF_TARGET_ESP32S3
#include <esp_heap_caps.h>
#include <esp_heap_caps_init.h>

// Made by the linker from borrow.lf
#define EACH_EMULATOR(X) X(nes) X(gb) X(pce) X(gw) X(lynx) X(sms) X(snes) X(pinball) X(winpin)
#define DECLARE(name) extern uint8_t _emulator_##name##_start[], _emulator_##name##_end[];
#define RANGE(name) {_emulator_##name##_start, _emulator_##name##_end, #name},
EACH_EMULATOR(DECLARE)

size_t borrow_emulator_memory(const char *running)
{
    struct { uint8_t *start, *end; const char *name; } r[] = {EACH_EMULATOR(RANGE)}, swap;
    int count = sizeof(r) / sizeof(r[0]);
    size_t largest = 0, total = 0;

    static bool done;
    if (done) // The heap refuses the same block twice, but it would have been written to by then
        return 0;
    done = true;

    // The one that runs keeps its own block. The gap this leaves splits the loan in two if it sat in the middle.
    for (int i = 0; running && i < count; i++)
        if (strcmp(r[i].name, running) == 0)
            r[i] = r[--count];
    if (running && count == sizeof(r) / sizeof(r[0])) // Not in the list: its own data would be lent out under it
    {
        RG_LOGE("No emulator is called '%s'", running);
        return 0;
    }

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
    // malloc() gives blocks up to 32 KB internal RAM first. A Game Boy Color game over 2 MB loads the rest of its 16 KB
    // banks while it plays, and four of those would use up the loan: from 16 KB on the PSRAM comes first now.
    if (running)
        heap_caps_malloc_extmem_enable(16 * 1024 - 1);
    RG_LOGI("Borrowed %d bytes of internal RAM from idle emulators, largest block %d", (int)total, (int)largest);
    return largest;
}
#else
size_t borrow_emulator_memory(const char *running)
{
    return 0;
}
#endif
