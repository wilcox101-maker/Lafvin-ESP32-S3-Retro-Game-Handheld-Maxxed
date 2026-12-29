// Reads the ROM files of a set out of its zip, found by checksum first and by name second.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
// Format: PKWARE APPNOTE.TXT 4.3 (local file header, central directory, end of central directory record).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#if defined(ESP_PLATFORM) && __has_include(<rom/miniz.h>) && !__has_include(<miniz.h>)
#include <rom/miniz.h> // ESP-IDF 4, as in rg_storage.c
#else
#include <miniz.h>
#endif
#include "arcade.h"

typedef struct
{
    uint32_t crc, packed, size, offset;
    uint16_t method;
    char name[26];
} entry_t;

static struct
{
    char dir[160], set[20];
    FILE *fp;
    entry_t *entries;
    int count;
} zip;

static inline uint32_t get16(const uint8_t *p) { return p[0] | p[1] << 8; }
static inline uint32_t get32(const uint8_t *p) { return get16(p) | get16(p + 2) << 16; }

void arc_zip_close(void)
{
    if (zip.fp)
        fclose(zip.fp);
    free(zip.entries);
    zip.fp = NULL, zip.entries = NULL, zip.count = 0, zip.set[0] = 0;
}

void arc_zip_dir(const char *dir)
{
    arc_zip_close();
    snprintf(zip.dir, sizeof(zip.dir), "%s", dir);
}

static bool open_set(const char *set)
{
    if (zip.fp && !strcmp(zip.set, set))
        return true;
    arc_zip_close();
    char path[200];
    snprintf(path, sizeof(path), "%s/%s.zip", zip.dir, set);
    if (!(zip.fp = fopen(path, "rb")))
        return false;
    snprintf(zip.set, sizeof(zip.set), "%s", set);

    // The end record is the last thing in the file, apart from a comment that sets do not have
    uint8_t tail[512], *directory = NULL;
    fseek(zip.fp, 0, SEEK_END);
    long file_size = ftell(zip.fp), n = file_size < (long)sizeof(tail) ? file_size : (long)sizeof(tail);
    fseek(zip.fp, file_size - n, SEEK_SET);
    if (fread(tail, 1, n, zip.fp) != (size_t)n)
        return false;
    for (long i = n - 22; i >= 0; i--)
    {
        if (get32(tail + i) != 0x06054b50)
            continue;
        uint32_t count = get16(tail + i + 10), size = get32(tail + i + 12), offset = get32(tail + i + 16);
        if (size > 0x10000 || !(directory = malloc(size)) || !(zip.entries = calloc(count, sizeof(entry_t))))
            break;
        fseek(zip.fp, offset, SEEK_SET);
        if (fread(directory, 1, size, zip.fp) != size)
            break;
        for (uint32_t pos = 0; zip.count < (int)count && pos + 46 <= size && get32(directory + pos) == 0x02014b50;)
        {
            const uint8_t *p = directory + pos;
            entry_t *e = &zip.entries[zip.count++];
            uint32_t name_size = get16(p + 28);
            e->method = get16(p + 10), e->crc = get32(p + 16), e->packed = get32(p + 20), e->size = get32(p + 24);
            e->offset = get32(p + 42);
            // Without the folder some zips keep the files in
            uint32_t start = 0;
            for (uint32_t k = 0; k < name_size && pos + 46 + k < size; k++)
                if (p[46 + k] == '/')
                    start = k + 1;
            snprintf(e->name, sizeof(e->name), "%.*s", (int)(name_size - start), (const char *)p + 46 + start);
            pos += 46 + name_size + get16(p + 30) + get16(p + 32);
        }
        break;
    }
    free(directory);
    return zip.count > 0;
}

static bool extract(const entry_t *e, uint8_t *out, size_t size)
{
    uint8_t header[30];
    if (fseek(zip.fp, e->offset, SEEK_SET) || fread(header, 1, 30, zip.fp) != 30 || get32(header) != 0x04034b50)
        return false;
    fseek(zip.fp, get16(header + 26) + get16(header + 28), SEEK_CUR);
    if (e->method == 0)
        return fread(out, 1, size, zip.fp) == size;
    if (e->method != 8) // Deflate
        return false;

    // The inflater wants the whole file in one buffer; a bigger file than asked for goes through a spare one
    uint8_t *whole = e->size == size ? out : malloc(e->size), *in = malloc(2048);
    tinfl_decompressor *inflater = malloc(sizeof(tinfl_decompressor));
    size_t left = e->packed, done = 0;
    tinfl_status status = TINFL_STATUS_FAILED;
    if (whole && in && inflater)
    {
        tinfl_init(inflater);
        do
        {
            size_t in_size = left < 2048 ? left : 2048, out_size = e->size - done;
            if (fread(in, 1, in_size, zip.fp) != in_size)
                break;
            left -= in_size;
            status = tinfl_decompress(inflater, in, &in_size, whole, whole + done, &out_size,
                                      TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF | (left ? TINFL_FLAG_HAS_MORE_INPUT : 0));
            done += out_size;
        } while (status == TINFL_STATUS_NEEDS_MORE_INPUT && left);
    }
    bool ok = status == TINFL_STATUS_DONE && done == e->size;
    if (ok && whole != out)
        memcpy(out, whole, size);
    if (whole != out)
        free(whole);
    free(in);
    free(inflater);
    return ok;
}

bool arc_zip_load(const char *set, const char *name, uint32_t crc, void *out, size_t size)
{
    if (!open_set(set))
        return false;
    for (int pass = 0; pass < 2; pass++) // A renamed file with the right contents beats the right name
        for (int i = 0; i < zip.count; i++)
        {
            const entry_t *e = &zip.entries[i];
            if (e->size >= size && (pass == 0 ? e->crc == crc : !strcasecmp(e->name, name)))
                return extract(e, out, size);
        }
    return false;
}
