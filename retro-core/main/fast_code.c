// See fast_code.h. Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0.
// Sources: ESP-IDF v5.3 components/esp_psram/mmu_psram_flash.c (the same for the whole program), esp_mm/esp_mmu_map.c
// (how to change the table while the program runs) and hal/esp32s3/include/hal/mmu_ll.h.
#include "shared.h"
#include "fast_code.h"

#ifdef CONFIG_IDF_TARGET_ESP32S3
#include <esp_cache.h>
#include <esp_heap_caps.h>
#include <esp_memory_utils.h>
#include <esp_mmu_map.h>
#include <esp_ota_ops.h>
#include <esp_private/cache_utils.h>
#include <hal/mmu_ll.h>
#include <soc/ext_mem_defs.h>

#define PAGE 0x10000
#define MOST_PAGES 16

typedef struct {
    uint32_t entry, flash, copy; // place in the table of pages, and what it says before and after
    void *memory;
} page_t;

static page_t pages[MOST_PAGES];
static int pageCount;

// No code or data outside the internal RAM between the two calls: the other core stands still and the caches are off.
// What the caches hold stays right, because the copy is the same as the original.
static void IRAM_ATTR __attribute__((noinline)) set_pages(int first, int count, bool copies)
{
    spi_flash_disable_interrupts_caches_and_other_cpu();
    for (int i = first; i < first + count; i++)
        ((volatile uint32_t *)DR_REG_MMU_TABLE)[pages[i].entry] = copies ? pages[i].copy : pages[i].flash;
    spi_flash_enable_interrupts_caches_and_other_cpu();
}

bool fast_code_add(const char *name, const void *start, const void *end)
{
    // Asks the table where this program sits in the flash, once: it must not find a copy there
    esp_ota_get_running_partition();

    // Instructions (0x42...) and data (0x3C...) share one table of pages, and only the data side reads single bytes
    uint32_t from = ((uint32_t)start & SOC_MMU_VADDR_MASK) / PAGE;
    uint32_t to = (((uint32_t)end - 1) & SOC_MMU_VADDR_MASK) / PAGE;
    int first = pageCount;

    for (uint32_t entry = from; entry <= to; entry++)
    {
        uint32_t flash = mmu_ll_read_entry(0, entry);
        if ((flash & SOC_MMU_TYPE) != SOC_MMU_ACCESS_FLASH || (flash & SOC_MMU_INVALID))
            continue; // Already moved with a neighbour
        esp_paddr_t address;
        mmu_target_t target;
        uint8_t *copy = pageCount < MOST_PAGES ? heap_caps_aligned_alloc(PAGE, PAGE, MALLOC_CAP_SPIRAM) : NULL;
        if (!copy || esp_mmu_vaddr_to_paddr(copy, &address, &target) != ESP_OK || target != MMU_TARGET_PSRAM0)
        {
            RG_LOGW("No memory to move %s", name);
            free(copy);
            for (; pageCount > first; pageCount--) // Not in use yet
                free(pages[pageCount - 1].memory);
            return false;
        }
        memcpy(copy, (const void *)(SOC_DROM_LOW + entry * PAGE), PAGE);
        esp_cache_msync(copy, PAGE, ESP_CACHE_MSYNC_FLAG_DIR_C2M);
        pages[pageCount++] = (page_t){entry, flash, (address / PAGE) | SOC_MMU_ACCESS_SPIRAM | SOC_MMU_VALID, copy};
    }
    set_pages(first, pageCount - first, true);
    RG_LOGI("Moved %s to the PSRAM, %d pages", name, pageCount - first);
    return true;
}

void fast_code_use(bool copies)
{
    set_pages(0, pageCount, copies);
}
#else
bool fast_code_add(const char *name, const void *start, const void *end)
{
    return false;
}

void fast_code_use(bool copies)
{
}
#endif
