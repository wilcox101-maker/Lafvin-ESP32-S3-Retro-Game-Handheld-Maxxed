// Reads ZIP archives. Written from PKWARE's APPNOTE 6.3 (4.3.7, 4.3.12, 4.3.16). The unpacker is miniz (MIT), which the
// ESP32-S3 has in its ROM. MIT licence, see extras/LICENCE.txt.
#include "zip.h"

#include <miniz.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ui.h>

#define DIRECTORY_MAX (1024 * 1024)
#define FILES_MAX     6000

typedef struct {uint32_t name, offset, packed, size; uint16_t name_length; uint8_t method, locked;} file_t;
struct zip {FILE *fp; char *directory; file_t *files; int count; uint32_t length;};

static uint32_t get16(const void *data)
{
    const uint8_t *in = data;
    return in[0] | in[1] << 8;
}

static uint32_t get32(const void *data)
{
    return get16(data) | get16((const uint8_t *)data + 2) << 16;
}

static bool read_at(FILE *fp, uint32_t offset, void *out, size_t size)
{
    return fseek(fp, offset, SEEK_SET) == 0 && fread(out, 1, size, fp) == size;
}

void zip_close(zip_t *zip)
{
    if (!zip)
        return;
    if (zip->fp)
        fclose(zip->fp);
    free(zip->directory);
    free(zip->files);
    free(zip);
}

static const char *open_archive(zip_t *zip, const char *path)
{
    zip->fp = fopen(path, "rb");
    if (!zip->fp || fseek(zip->fp, 0, SEEK_END) != 0)
        return "The file can't be opened.";
    const long length = ftell(zip->fp);
    if (length < 22)
        return "The file is not an EPUB book.";
    zip->length = length;

    // The end record is the last thing in the file, but for a comment of up to 64 KB
    const uint32_t tail = length < 65557 ? length : 65557;
    char *end = plat_alloc(tail);
    if (!end)
        return "Not enough memory.";
    int64_t found = -1;
    if (read_at(zip->fp, length - tail, end, tail))
        for (found = tail - 22; found >= 0 && get32(end + found) != 0x06054b50; found--)
            ;
    uint32_t entries = 0, size = 0, offset = 0;
    if (found >= 0)
    {
        entries = get16(end + found + 10);
        size = get32(end + found + 12);
        offset = get32(end + found + 16);
    }
    free(end);
    if (found < 0)
        return "The file is not an EPUB book, or its end is missing.";
    if (!entries || entries > FILES_MAX || size < 46 || size > DIRECTORY_MAX || offset > zip->length || size > zip->length - offset)
        return "The book's list of contents is damaged or too long.";

    zip->directory = plat_alloc(size);
    zip->files = plat_alloc(entries * sizeof(file_t));
    if (!zip->directory || !zip->files)
        return "Not enough memory.";
    if (!read_at(zip->fp, offset, zip->directory, size))
        return "The card could not be read.";
    for (uint32_t at = 0; zip->count < entries && at + 46 <= size;)
    {
        const char *entry = zip->directory + at;
        const uint32_t name = get16(entry + 28), more = get16(entry + 30) + get16(entry + 32);
        if (get32(entry) != 0x02014b50 || name + more > size - at - 46)
            break;
        zip->files[zip->count++] = (file_t){
            .name = at + 46, .name_length = name, .offset = get32(entry + 42), .packed = get32(entry + 20),
            .size = get32(entry + 24), .method = get16(entry + 10) > 255 ? 255 : get16(entry + 10), .locked = entry[8] & 1,
        };
        at += 46 + name + more;
    }
    return zip->count ? NULL : "The book's list of contents is damaged.";
}

zip_t *zip_open(const char *path, const char **error)
{
    zip_t *zip = plat_alloc(sizeof(zip_t));
    *error = zip ? open_archive(zip, path) : "Not enough memory.";
    if (*error)
    {
        zip_close(zip);
        return NULL;
    }
    return zip;
}

int zip_find(const zip_t *zip, const char *name)
{
    const size_t length = strlen(name);
    for (int i = 0; i < zip->count; i++)
        if (zip->files[i].name_length == length && memcmp(zip->directory + zip->files[i].name, name, length) == 0)
            return i;
    return -1;
}

uint32_t zip_size(const zip_t *zip, int file)
{
    return file >= 0 && file < zip->count ? zip->files[file].size : 0;
}

static bool unpack(zip_t *zip, uint32_t left, char *out, size_t size)
{
    const size_t step = 8 * 1024;
    tinfl_decompressor *state = plat_alloc(sizeof(tinfl_decompressor)); // 11 KB, too large for the stack
    uint8_t *in = plat_alloc(step);
    size_t have = 0, at = 0, done = 0;
    bool ok = state && in;
    if (ok)
        tinfl_init(state);
    while (ok)
    {
        if (at == have && left)
        {
            have = fread(in, 1, left < step ? left : step, zip->fp);
            at = 0;
            left -= have;
            ok = have > 0;
            if (!ok)
                break;
        }
        size_t used = have - at, made = size - done;
        const tinfl_status status = tinfl_decompress(state, in + at, &used, (uint8_t *)out, (uint8_t *)out + done, &made,
            TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF | (left ? TINFL_FLAG_HAS_MORE_INPUT : 0));
        at += used;
        done += made;
        if (status == TINFL_STATUS_DONE)
            break;
        // Anything but "needs more input" means damaged; so does asking for more when there is none
        ok = status == TINFL_STATUS_NEEDS_MORE_INPUT && (left || at < have) && (used || made || at == have);
    }
    free(state);
    free(in);
    return ok && done == size;
}

char *zip_read(zip_t *zip, int number, size_t max, size_t *size)
{
    uint8_t header[30];
    if (number < 0 || number >= zip->count)
        return NULL;
    const file_t *file = &zip->files[number];
    if (file->locked || file->size > max || file->offset > zip->length - 30 || !read_at(zip->fp, file->offset, header, sizeof(header)) ||
        get32(header) != 0x04034b50)
        return NULL;
    const uint64_t start = (uint64_t)file->offset + 30 + get16(header + 26) + get16(header + 28);
    if (start + file->packed > zip->length || fseek(zip->fp, start, SEEK_SET) != 0)
        return NULL;
    char *out = plat_alloc(file->size + 1);
    if (!out)
        return NULL;
    const bool ok = !file->size ? true : file->method == 0 ? file->packed == file->size && fread(out, 1, file->size, zip->fp) == file->size
                                 : file->method == 8 && unpack(zip, file->packed, out, file->size);
    if (!ok)
    {
        free(out);
        return NULL;
    }
    if (size)
        *size = file->size;
    return out;
}
