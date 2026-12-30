#include "rg_update.h"
#include "rg_signature.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The file layout below is fixed by tools/mkfw.py, create_image():
//   0x8000  partition table, 32-byte entries, then an MD5 entry, padded with 0xFF to 0xC00 bytes
//   ...     each partition's data at its flash offset
//   end     256-byte footer: "RG_IMG_0", name[28], version[28], target[28], time, crc32, padding
#define TABLE_OFFSET 0x8000
#define TABLE_SIZE   0xC00
#define FOOTER_SIZE  256
#define FOOTER_SIGNED 100 // of these, the rest holds the signature: "SIG1", its length, itself, 0xFF
#define BLOCK_SIZE   0x10000 // app partitions are 64 KB aligned (mkfw.py), so blocks never straddle one
#define SECTOR_SIZE  0x1000

typedef struct __attribute__((packed))
{
    uint8_t magic[2]; // AA 50
    uint8_t type;
    uint8_t subtype;
    uint32_t offset;
    uint32_t size;
    char label[16];
    uint32_t flags;
} table_entry_t;

#if defined(RG_UPDATE_HOST_TEST)
// Host test: a fake flash chip in memory, see tools/tests/test_update.c
extern uint8_t *fake_flash;
extern size_t fake_flash_size;
extern int fake_fail_after_writes; // < 0: never fail
uint32_t rg_crc32(uint32_t crc, const uint8_t *buf, size_t len);
static bool flash_read(uint32_t address, void *buffer, size_t size)
{
    if (address + size > fake_flash_size)
        return false;
    memcpy(buffer, fake_flash + address, size);
    return true;
}
static bool flash_erase(uint32_t address, size_t size)
{
    if (address + size > fake_flash_size || address % SECTOR_SIZE || size % SECTOR_SIZE)
        return false;
    memset(fake_flash + address, 0xFF, size);
    return true;
}
static bool flash_write(uint32_t address, const void *buffer, size_t size)
{
    if (address + size > fake_flash_size)
        return false;
    if (fake_fail_after_writes == 0)
        return false;
    if (fake_fail_after_writes > 0)
        fake_fail_after_writes--;
    for (size_t i = 0; i < size; ++i) // NOR flash can only clear bits
        fake_flash[address + i] &= ((const uint8_t *)buffer)[i];
    return true;
}
#define update_malloc malloc
#elif defined(ESP_PLATFORM)
#include <esp_flash.h>
#include "rg_utils.h"
static bool flash_read(uint32_t address, void *buffer, size_t size)
{
    return esp_flash_read(NULL, buffer, address, size) == ESP_OK;
}
static bool flash_erase(uint32_t address, size_t size)
{
    return esp_flash_erase_region(NULL, address, size) == ESP_OK;
}
static bool flash_write(uint32_t address, const void *buffer, size_t size)
{
    return esp_flash_write(NULL, buffer, address, size) == ESP_OK;
}
#define update_malloc malloc
#else
// No flash to write on this platform (SDL2 build)
#include "rg_utils.h"
static bool flash_read(uint32_t address, void *buffer, size_t size) { return false; }
static bool flash_erase(uint32_t address, size_t size) { return false; }
static bool flash_write(uint32_t address, const void *buffer, size_t size) { return false; }
#define update_malloc malloc
#endif

static bool is_blank(const uint8_t *data, size_t size)
{
    for (size_t i = 0; i < size; ++i)
        if (data[i] != 0xFF)
            return false;
    return true;
}

// The launcher and the updater decide. Recovery mode in the other apps hands over to the updater without writing
// anything, so they do without the code for it.
static bool checks_signature(void)
{
#ifdef RG_PROJECT_APP
    if (strcmp(RG_PROJECT_APP, "launcher") != 0 && strcmp(RG_PROJECT_APP, "updater") != 0)
        return false;
#endif
    return rg_signature_have_keys();
}

static uint32_t get_u32(const uint8_t *p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
}

static long file_size(FILE *fp)
{
    if (fseek(fp, 0, SEEK_END) != 0)
        return -1;
    return ftell(fp);
}

static bool read_at(FILE *fp, long offset, void *buffer, size_t size)
{
    return fseek(fp, offset, SEEK_SET) == 0 && fread(buffer, 1, size, fp) == size;
}

// An entry is usable only if it is an app that lies fully inside the image, on 64 KB bounds,
// clear of the boot loader and the table itself.
static bool entry_is_app(const table_entry_t *entry, long image_size)
{
    if (entry->magic[0] != 0xAA || entry->magic[1] != 0x50 || entry->type != 0)
        return false;
    if (entry->offset < 0x10000 || entry->offset % BLOCK_SIZE || entry->size % BLOCK_SIZE || entry->size == 0)
        return false;
    return (uint64_t)entry->offset + entry->size <= (uint64_t)image_size;
}

static const char *read_footer(FILE *fp, const char *target, rg_update_info_t *info)
{
    uint8_t footer[FOOTER_SIZE];
    long size = file_size(fp);
    if (size < TABLE_OFFSET + TABLE_SIZE + FOOTER_SIZE || !read_at(fp, size - FOOTER_SIZE, footer, FOOTER_SIZE))
        return "The file is too small to be a firmware image.";
    if (memcmp(footer, "RG_IMG_0", 8) != 0)
        return "This is not a Retro-Go firmware image.";
    memcpy(info->name, footer + 8, 28);
    memcpy(info->version, footer + 36, 28);
    memcpy(info->target, footer + 64, 28);
    info->timestamp = get_u32(footer + 92);
    info->crc32 = get_u32(footer + 96);
    if (!target || strcmp(info->target, target) != 0)
        return "This image was built for a different device.";
    return NULL;
}

const char *rg_update_read_info(const char *path, const char *target, rg_update_info_t *info)
{
    *info = (rg_update_info_t){0};
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return "The image file could not be opened.";
    const char *error = read_footer(fp, target, info);
    fclose(fp);
    return error;
}

const char *rg_update_check_image(const char *path, const char *target, rg_update_info_t *info,
                                  rg_update_progress_cb_t progress)
{
    const char *error = NULL;
    uint8_t footer[FOOTER_SIZE];
    rg_signature_t *signature = NULL;
    uint8_t *buffer = NULL, *device_table = NULL;
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return "The image file could not be opened.";

    long body = file_size(fp) - FOOTER_SIZE;
    rg_update_info_t temp = {0};
    error = read_footer(fp, target, &temp);
    if (info)
        *info = temp;
    if (error)
        goto done;

    buffer = update_malloc(BLOCK_SIZE);
    device_table = update_malloc(TABLE_SIZE);
    if (!buffer || !device_table)
    {
        error = "Out of memory.";
        goto done;
    }

    if (checks_signature())
    {
        if (!read_at(fp, body, footer, FOOTER_SIZE))
        {
            error = "The image file could not be read.";
            goto done;
        }
        if (is_blank(footer + FOOTER_SIGNED, FOOTER_SIZE - FOOTER_SIGNED))
            temp.signature = RG_UPDATE_NOT_SIGNED;
        else if (!(signature = rg_signature_begin(RG_SIGNATURE_FIRMWARE)))
        {
            error = "Out of memory.";
            goto done;
        }
    }

    uint32_t crc = 0;
    if (fseek(fp, 0, SEEK_SET) != 0)
    {
        error = "The image file could not be read.";
        goto done;
    }
    for (long done = 0; done < body;)
    {
        size_t chunk = (body - done) < BLOCK_SIZE ? (size_t)(body - done) : BLOCK_SIZE;
        if (fread(buffer, 1, chunk, fp) != chunk)
        {
            error = "The image file could not be read.";
            goto done;
        }
        crc = rg_crc32(crc, buffer, chunk);
        if (signature)
            rg_signature_add(signature, buffer, chunk);
        done += chunk;
        if (progress)
            progress("Checking", (int)((int64_t)done * 100 / body));
    }
    if (crc != temp.crc32)
    {
        error = "The image is damaged (checksum mismatch).";
        goto done;
    }

    if (signature)
    {
        const uint8_t *sig = footer + FOOTER_SIGNED;
        const size_t size = sig[4];
        const bool shaped = memcmp(sig, "SIG1", 4) == 0 && size >= 8 && size <= RG_SIGNATURE_MAX &&
                            is_blank(sig + 5 + size, FOOTER_SIZE - FOOTER_SIGNED - 5 - size);
        rg_signature_add(signature, footer, FOOTER_SIGNED);
        const bool good = rg_signature_end(signature, sig + 5, shaped ? size : 0);
        signature = NULL;
        if (!good)
        {
            error = "The signature is wrong. This file does\nnot come from the maker of the firmware.";
            goto done;
        }
        temp.signature = RG_UPDATE_SIGNED;
    }
    if (info)
        *info = temp;

    // The partitions must sit exactly where they already are in flash: this code never
    // rewrites the table or the boot loader, so a different layout needs a USB flash.
    if (!read_at(fp, TABLE_OFFSET, buffer, TABLE_SIZE) || !flash_read(TABLE_OFFSET, device_table, TABLE_SIZE))
    {
        error = "The partition table could not be read.";
        goto done;
    }
    if (memcmp(buffer, device_table, TABLE_SIZE) != 0)
    {
        error = "The image has a different flash layout.\nIt must be flashed over USB.";
        goto done;
    }

    int apps = 0;
    for (size_t pos = 0; pos + sizeof(table_entry_t) <= TABLE_SIZE; pos += sizeof(table_entry_t))
    {
        table_entry_t entry;
        memcpy(&entry, buffer + pos, sizeof(entry));
        if (entry.magic[0] != 0xAA || entry.magic[1] != 0x50)
            break;
        if (entry.type == 0)
        {
            if (!entry_is_app(&entry, body))
            {
                error = "The image's partition table is not valid.";
                goto done;
            }
            apps++;
        }
    }
    if (apps == 0)
        error = "The image holds no apps.";

done:
    if (signature)
        rg_signature_end(signature, NULL, 0);
    free(buffer);
    free(device_table);
    fclose(fp);
    return error;
}

const char *rg_update_write_apps(const char *path, const char *only_label, const char *skip_label,
                                 rg_update_progress_cb_t progress)
{
    const char *error = NULL;
    uint8_t *table = NULL, *wanted = NULL, *actual = NULL;
    int written_partitions = 0;
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return "The image file could not be opened.";

    long body = file_size(fp) - FOOTER_SIZE;
    table = update_malloc(TABLE_SIZE);
    wanted = update_malloc(BLOCK_SIZE);
    actual = update_malloc(BLOCK_SIZE);
    if (!table || !wanted || !actual)
    {
        error = "Out of memory.";
        goto done;
    }
    if (body < TABLE_OFFSET + TABLE_SIZE || !read_at(fp, TABLE_OFFSET, table, TABLE_SIZE))
    {
        error = "The image file could not be read.";
        goto done;
    }

    for (size_t pos = 0; pos + sizeof(table_entry_t) <= TABLE_SIZE; pos += sizeof(table_entry_t))
    {
        table_entry_t entry;
        char label[17] = {0};
        memcpy(&entry, table + pos, sizeof(entry));
        if (entry.magic[0] != 0xAA || entry.magic[1] != 0x50)
            break;
        if (entry.type != 0)
            continue;
        memcpy(label, entry.label, 16);
        if (only_label && strcmp(label, only_label) != 0)
            continue;
        if (skip_label && strcmp(label, skip_label) == 0)
            continue;
        if (!entry_is_app(&entry, body))
        {
            error = "The image's partition table is not valid.";
            goto done;
        }

        for (uint32_t done = 0; done < entry.size; done += BLOCK_SIZE)
        {
            uint32_t address = entry.offset + done;
            if (progress)
                progress(label, (int)((uint64_t)done * 100 / entry.size));
            if (!read_at(fp, address, wanted, BLOCK_SIZE))
            {
                error = "The image file could not be read.";
                goto done;
            }
            if (!flash_read(address, actual, BLOCK_SIZE))
            {
                error = "Flash read failed.";
                goto done;
            }
            if (memcmp(wanted, actual, BLOCK_SIZE) == 0)
                continue; // already right: nothing to erase, nothing to wear
            if (!flash_erase(address, BLOCK_SIZE))
            {
                error = "Flash erase failed.";
                goto done;
            }
            // Write sector by sector and leave blank sectors erased
            for (uint32_t sector = 0; sector < BLOCK_SIZE; sector += SECTOR_SIZE)
            {
                if (is_blank(wanted + sector, SECTOR_SIZE))
                    continue;
                if (!flash_write(address + sector, wanted + sector, SECTOR_SIZE))
                {
                    error = "Flash write failed.";
                    goto done;
                }
            }
            if (!flash_read(address, actual, BLOCK_SIZE) || memcmp(wanted, actual, BLOCK_SIZE) != 0)
            {
                error = "Flash verify failed.";
                goto done;
            }
        }
        if (progress)
            progress(label, 100);
        written_partitions++;
    }

    if (!error && written_partitions == 0)
        error = "The image does not hold that app.";

done:
    free(table);
    free(wanted);
    free(actual);
    fclose(fp);
    return error;
}
