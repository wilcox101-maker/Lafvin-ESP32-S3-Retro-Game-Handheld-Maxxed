/**
 * @file esp_extmem.c
 * @brief External memory for the ESP32-S3 Quake port.
 *
 * The converted PAK (tens of MB) does not fit in flash nor in PSRAM, so it is
 * read from the SD card in EXT_CACHE_BLOCK_SIZE blocks, which are kept in a
 * large PSRAM cache (CLOCK replacement). After a level has been played for a
 * few seconds, virtually all accesses hit the cache.
 *
 * Savegames and settings are 64 kB slots at the end of the virtual external memory, as on the
 * MG24. Here each slot is a file on the card (Retro-Go port): the slot in use is kept in PSRAM
 * and extMemCommit() writes it out.
 *
 *  This program is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU General Public License
 *  as published by the Free Software Foundation; either version 2
 *  of the License, or (at your option) any later version.
 */
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <rg_system.h>
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "quakedef.h"
#include "extMemory.h"
#include "board_config.h"
#include "quake_port.h"
#undef printf
#undef snprintf

#define NO_SLOT                 0xFFFF
#define NO_BLOCK                0xFFFFFFFF
#define NVM_SLOT_SIZE           SAVE_GAME_SIZE
#define NVM_SLOTS               (MAX_SAVEGAMES + 1)     // settings first, see nvmData_t in quakedef.h
#define NVM_START               (EXT_FLASH_VIRTUAL_SIZE - NVM_SLOTS * NVM_SLOT_SIZE)
#define NVM_NO_SLOT             0xFFFFFFFF

#define ESP_LOGE(tag, ...) RG_LOGE(__VA_ARGS__)
#define ESP_LOGI(tag, ...) RG_LOGI(__VA_ARGS__)

uint32_t currentExtAddress;
uint32_t extCacheLastBlock = NO_BLOCK;
const uint8_t *extCacheLastData;
uint8_t extMemAsynchByte;

static int pakFile = -1;             // POSIX fd: whole blocks per read() call (stdio unbuffered reads byte by byte)
static uint32_t pakSize;
static uint32_t numBlocks;
static uint16_t *blockToSlot;        // PAK block -> cache slot
static uint32_t *slotToBlock;        // cache slot -> PAK block
static uint8_t *slotReferenced;      // CLOCK "second chance" bits
static uint8_t *slotData;            // PSRAM cache data
static uint32_t numSlots;
static uint32_t clockHand;
static uint8_t *bounceBuffer;        // internal DMA-capable buffer for SD reads
static uint32_t cacheMisses;

static char savePath[RG_PATH_MAX + 1];      // without the slot's own ending
static const char *redirectPath;            // file used for the last slot instead of its own
static uint8_t *nvmData;                    // the slot in use
static uint32_t nvmSlot = NVM_NO_SLOT;
static bool nvmDirty, nvmFailed;
static const char *errorText = "";

const char *extMemError(void)
{
    return errorText;
}

uint32_t qk_build_stamp(void)
{
    // Savegames are memory images with pointers in them: only the very build that wrote one, with
    // the same game data, can take it back as it is.
    uint32_t stamp;
    memcpy(&stamp, esp_app_get_description()->app_elf_sha256, sizeof(stamp));
    stamp ^= pakSize * 2654435761u;
#ifdef QK_SELFTEST
    extern uint32_t qk_test_stamp;
    stamp ^= qk_test_stamp;
#endif
    return stamp ? stamp : 1;
}

static void nvmPath(uint32_t slot, char *path, size_t size)
{
    if (slot == NVM_SLOTS - 1 && redirectPath)
        snprintf(path, size, "%s", redirectPath);
    else if (slot == 0)
        snprintf(path, size, "%s.cfg", savePath);
    else
        snprintf(path, size, "%s.s%u", savePath, (unsigned) slot - 1);
}

bool extMemSettingsSaved(void)
{
    char path[RG_PATH_MAX + 16];
    nvmPath(0, path, sizeof(path));
    return rg_storage_exists(path);
}

void extMemCommit(void)
{
    char path[RG_PATH_MAX + 16];
    if (!nvmDirty || nvmSlot == NVM_NO_SLOT)
        return;
    nvmDirty = false;
    nvmPath(nvmSlot, path, sizeof(path));
    rg_storage_mkdir(rg_dirname(path));
    // the settings are a few hundred bytes of text, a savegame uses most of its slot
    size_t size = nvmSlot ? sizeof(savegame_t) : NVM_SLOT_SIZE;
    while (!nvmSlot && size > 4 && *(uint32_t*) &nvmData[size - 4] == 0xFFFFFFFF)
        size -= 4;
    nvmFailed = !rg_storage_write_file(path, nvmData, size, redirectPath ? 0 : RG_FILE_ATOMIC_WRITE);
    if (nvmFailed)
        ESP_LOGE(TAG, "Cannot write %s", path);
}

bool extMemCommitFailed(void)
{
    return nvmFailed;
}

void extMemRedirect(const char *filename)
{
    extMemCommit();
    redirectPath = filename;
    nvmSlot = NVM_NO_SLOT;
    nvmFailed = false;
}

static void nvmSelect(uint32_t slot, bool load)
{
    char path[RG_PATH_MAX + 16];
    if (nvmSlot == slot)
        return;
    extMemCommit();
    nvmSlot = slot;
    memset(nvmData, 0xFF, NVM_SLOT_SIZE);
    if (load)
    {
        nvmPath(slot, path, sizeof(path));
        int f = open(path, O_RDONLY);
        if (f >= 0)
        {
            read(f, nvmData, NVM_SLOT_SIZE);
            close(f);
        }
    }
}

static void nvmRead(uint32_t offset, uint8_t *dest, uint32_t size)
{
    while (size)
    {
        uint32_t slot = offset / NVM_SLOT_SIZE, inSlot = offset % NVM_SLOT_SIZE;
        uint32_t chunk = NVM_SLOT_SIZE - inSlot < size ? NVM_SLOT_SIZE - inSlot : size;
        if (slot != nvmSlot && chunk <= 64)
        {
            // the save menu looks at a few bytes of every slot
            char path[RG_PATH_MAX + 16];
            memset(dest, 0xFF, chunk);
            nvmPath(slot, path, sizeof(path));
            int f = open(path, O_RDONLY);
            if (f >= 0)
            {
                if (lseek(f, inSlot, SEEK_SET) == (off_t) inSlot)
                    read(f, dest, chunk);
                close(f);
            }
        }
        else
        {
            nvmSelect(slot, true);
            memcpy(dest, nvmData + inSlot, chunk);
        }
        dest += chunk;
        offset += chunk;
        size -= chunk;
    }
}

uint32_t extMemGetCacheMisses(void)
{
    return cacheMisses;
}

uint32_t extMemGetPakSize(void)
{
    return pakSize;
}

int extMemInit(const char *pakPath, const char *saves)
{
    pakFile = open(pakPath, O_RDONLY);
    struct stat st;
    struct { char id[4]; uint32_t offset, size; } header;
    errorText = "Cannot read the game file.";
    if (pakFile < 0 || fstat(pakFile, &st) != 0 || read(pakFile, &header, sizeof(header)) != sizeof(header))
        return -1;
    if (memcmp(header.id, "PACK", 4) != 0)
    {
        errorText = "This is not a Quake PAK file.";
        return -1;
    }
    // the converter puts the file list first, id's own tools put it last
    if (header.offset != sizeof(header))
    {
        errorText = "This PAK is not converted yet.\nSee docs/lafvin/quake.md.";
        return -1;
    }
    errorText = "Not enough memory.";
    snprintf(savePath, sizeof(savePath), "%s", saves);
    nvmData = heap_caps_malloc(NVM_SLOT_SIZE, MALLOC_CAP_SPIRAM);
    if (!nvmData)
        return -1;
    pakSize = st.st_size;
    numBlocks = (pakSize + EXT_CACHE_BLOCK_SIZE - 1) / EXT_CACHE_BLOCK_SIZE;
    //
    bounceBuffer = heap_caps_malloc(EXT_CACHE_BLOCK_SIZE, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    blockToSlot = heap_caps_malloc(numBlocks * sizeof(*blockToSlot), MALLOC_CAP_SPIRAM);
    if (!bounceBuffer || !blockToSlot)
    {
        ESP_LOGE(TAG, "Out of memory");
        return -1;
    }
    for (uint32_t i = 0; i < numBlocks; i++)
    {
        blockToSlot[i] = NO_SLOT;
    }
    // use as much PSRAM as possible for the cache
    size_t freePsram = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
    if (freePsram < EXT_CACHE_PSRAM_RESERVE + 64 * EXT_CACHE_BLOCK_SIZE)
    {
        ESP_LOGE(TAG, "Not enough PSRAM for the PAK cache (%u bytes free)", (unsigned) freePsram);
        return -1;
    }
    numSlots = (freePsram - EXT_CACHE_PSRAM_RESERVE) / (EXT_CACHE_BLOCK_SIZE + sizeof(*slotToBlock) + sizeof(*slotReferenced));
    if (numSlots > NO_SLOT - 1)
    {
        numSlots = NO_SLOT - 1;
    }
    if (numSlots > numBlocks)
    {
        numSlots = numBlocks;       // the whole PAK fits!
    }
    slotData = heap_caps_malloc(numSlots * EXT_CACHE_BLOCK_SIZE, MALLOC_CAP_SPIRAM);
    slotToBlock = heap_caps_malloc(numSlots * sizeof(*slotToBlock), MALLOC_CAP_SPIRAM);
    slotReferenced = heap_caps_calloc(numSlots, sizeof(*slotReferenced), MALLOC_CAP_SPIRAM);
    if (!slotData || !slotToBlock || !slotReferenced)
    {
        ESP_LOGE(TAG, "Cannot allocate PAK cache");
        return -1;
    }
    for (uint32_t i = 0; i < numSlots; i++)
    {
        slotToBlock[i] = NO_BLOCK;
    }
    ESP_LOGI(TAG, "PAK: %u bytes, cache: %u x %u bytes (%u%% of the PAK)", (unsigned) pakSize, (unsigned) numSlots,
        EXT_CACHE_BLOCK_SIZE, (unsigned) (100ULL * numSlots / numBlocks));
    errorText = "";
    return 0;
}

static const uint8_t* getBlock(uint32_t block)
{
    uint32_t slot = blockToSlot[block];
    if (slot != NO_SLOT)
    {
        slotReferenced[slot] = 1;
        return &slotData[slot * EXT_CACHE_BLOCK_SIZE];
    }
    // miss: find a victim (CLOCK)
    while (1)
    {
        slot = clockHand;
        clockHand = clockHand + 1 < numSlots ? clockHand + 1 : 0;
        if (!slotReferenced[slot])
        {
            break;
        }
        slotReferenced[slot] = 0;
    }
    if (slotToBlock[slot] != NO_BLOCK)
    {
        blockToSlot[slotToBlock[slot]] = NO_SLOT;
        if (extCacheLastBlock == slotToBlock[slot])
        {
            extCacheLastBlock = NO_BLOCK;
        }
    }
    uint8_t *data = &slotData[slot * EXT_CACHE_BLOCK_SIZE];
    uint32_t position = block * EXT_CACHE_BLOCK_SIZE;
    uint32_t size = pakSize - position < EXT_CACHE_BLOCK_SIZE ? pakSize - position : EXT_CACHE_BLOCK_SIZE;
    ssize_t rd = 0;
    if (lseek(pakFile, position, SEEK_SET) == (off_t) position)
    {
        rd = read(pakFile, bounceBuffer, size);
        if (rd < 0)
        {
            rd = 0;
        }
    }
    if (rd != (ssize_t) size)
    {
        ESP_LOGE(TAG, "SD read error at %u (%u/%u)", (unsigned) position, (unsigned) rd, (unsigned) size);
    }
    memcpy(data, bounceBuffer, rd);
    memset(data + rd, 0xFF, EXT_CACHE_BLOCK_SIZE - rd);
    slotToBlock[slot] = block;
    blockToSlot[block] = slot;
    slotReferenced[slot] = 1;
    cacheMisses++;
    return data;
}

uint8_t extMemReadByteSlow(uint32_t offset)
{
    uint8_t b;
    extMemRead(offset, &b, 1);
    return b;
}

void* extMemRead(uint32_t offset, void *dest, uint32_t length)
{
    uint8_t *d = dest;
    offset &= SPI_ADDRESS_MASK;
    while (length)
    {
        uint32_t fileOffset = offset - PAK_FILE_OFFSET;
        uint32_t chunk;
        if (offset >= PAK_FILE_OFFSET && fileOffset < pakSize)
        {
            uint32_t block = fileOffset / EXT_CACHE_BLOCK_SIZE;
            uint32_t inBlock = fileOffset & (EXT_CACHE_BLOCK_SIZE - 1);
            const uint8_t *data = getBlock(block);
            extCacheLastBlock = block;
            extCacheLastData = data;
            chunk = EXT_CACHE_BLOCK_SIZE - inBlock;
            if (chunk > length)
            {
                chunk = length;
            }
            memcpy(d, data + inBlock, chunk);
        }
        else if (offset >= NVM_START)
        {
            chunk = length;
            if (offset + chunk > EXT_FLASH_VIRTUAL_SIZE)
            {
                chunk = EXT_FLASH_VIRTUAL_SIZE - offset;
            }
            nvmRead(offset - NVM_START, d, chunk);
        }
        else
        {
            // unmapped: behave like erased flash. Stop at the next mapped region.
            chunk = length;
            if (offset < PAK_FILE_OFFSET && offset + chunk > PAK_FILE_OFFSET)
            {
                chunk = PAK_FILE_OFFSET - offset;
            }
            if (offset < NVM_START && offset + chunk > NVM_START)
            {
                chunk = NVM_START - offset;
            }
            memset(d, 0xFF, chunk);
        }
        d += chunk;
        offset += chunk;
        length -= chunk;
    }
    return dest;
}

static bool nvmRange(uint32_t *address, uint32_t size)
{
    *address &= SPI_ADDRESS_MASK;
    if (*address < NVM_START || *address + size > EXT_FLASH_VIRTUAL_SIZE
        || (*address - NVM_START) / NVM_SLOT_SIZE != (*address + size - 1 - NVM_START) / NVM_SLOT_SIZE)
    {
        ESP_LOGE(TAG, "Write outside a savegame slot: 0x%08x, %u bytes", (unsigned) *address, (unsigned) size);
        return false;
    }
    *address -= NVM_START;
    return true;
}

// The engine only erases whole slots, before it writes one
void extMemErase(uint32_t address, uint32_t size)
{
    if (size && nvmRange(&address, size))
    {
        nvmSelect(address / NVM_SLOT_SIZE, false);
        memset(nvmData, 0xFF, NVM_SLOT_SIZE);
        nvmDirty = true;
    }
}

void extMemProgram(uint32_t address, uint8_t *buffer, uint32_t size)
{
    if (size && nvmRange(&address, size))
    {
        nvmSelect(address / NVM_SLOT_SIZE, true);
        memcpy(nvmData + address % NVM_SLOT_SIZE, buffer, size);
        nvmDirty = true;
    }
}

void extMemWrite(uint32_t address, void *buffer, uint32_t size)
{
    extMemErase(address, size);
    extMemProgram(address, buffer, size);
}
