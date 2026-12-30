#include "rg_backup.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#define MAGIC       "RGSETBK1"
#define HEADER_SIZE (8 + 32 + 4 + 4)
#define MAX_SIZE    (1024 * 1024) // of the backup file
#define MAX_FILES   200
#define PATH_SIZE   300

uint32_t rg_crc32(uint32_t crc, const uint8_t *buf, size_t len);

static const char *NOTHING = "There are no settings to back up yet.";

typedef struct
{
    uint8_t *data;
    size_t size;
} blob_t;

static uint32_t get_u32(const uint8_t *p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put_u32(uint8_t *p, uint32_t value)
{
    p[0] = value, p[1] = value >> 8, p[2] = value >> 16, p[3] = value >> 24;
}

static bool append(blob_t *blob, const void *data, size_t size)
{
    if (blob->size + size > MAX_SIZE)
        return false;
    uint8_t *bigger = realloc(blob->data, blob->size + size + 1);
    if (!bigger)
        return false;
    blob->data = bigger;
    if (data)
        memcpy(bigger + blob->size, data, size);
    blob->size += size;
    return true;
}

static bool read_whole(const char *path, blob_t *out)
{
    *out = (blob_t){0};
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return false;
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    bool ok = size >= 0 && append(out, NULL, size) && fread(out->data, 1, size, fp) == (size_t)size;
    fclose(fp);
    if (!ok)
    {
        free(out->data);
        *out = (blob_t){0};
    }
    return ok;
}

static bool write_whole(const char *path, const void *data, size_t size)
{
    FILE *fp = fopen(path, "wb");
    if (!fp)
        return false;
    bool ok = fwrite(data, 1, size, fp) == size;
    ok = fclose(fp) == 0 && ok;
    blob_t back = {0};
    ok = ok && read_whole(path, &back) && back.size == size && memcmp(back.data, data, size) == 0;
    free(back.data);
    return ok;
}

// The folder's own files, not hidden ones and not boot.json
static bool wanted(const char *dir, const char *name, char *path)
{
    struct stat st;
    if (name[0] == '.' || strcasecmp(name, "boot.json") == 0 || strchr(name, '/') || strchr(name, '\\'))
        return false;
    return snprintf(path, PATH_SIZE, "%s/%s", dir, name) < PATH_SIZE && stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

// Goes to the next file in a checked backup. Returns NULL after the last one.
static const uint8_t *next_file(const blob_t *blob, size_t *pos, const char **name, uint32_t *size)
{
    const size_t end = blob->size - 4;
    if (*pos >= end)
        return NULL;
    const uint8_t *start = blob->data + *pos, *zero = memchr(start, 0, end - *pos);
    if (!zero || (size_t)(blob->data + end - zero) < 1 + 4)
        return NULL;
    *name = (const char *)start;
    *size = get_u32(zero + 1);
    const uint8_t *data = zero + 1 + 4;
    if (*size > (size_t)(blob->data + end - data))
        return NULL;
    *pos = data + *size - blob->data;
    return data;
}

static const char *load(const char *path, blob_t *blob, rg_backup_info_t *info)
{
    char other[PATH_SIZE];
    // The power may have gone after the old backup was deleted and before the new one got its name
    if (!read_whole(path, blob) && (snprintf(other, sizeof(other), "%s.new", path), !read_whole(other, blob)))
        return "There is no backup, or it could not be read.";

    const char *name;
    uint32_t size;
    size_t pos = HEADER_SIZE;
    int files = 0;
    bool ok = blob->size >= HEADER_SIZE + 4 && memcmp(blob->data, MAGIC, 8) == 0 &&
              rg_crc32(0, blob->data, blob->size - 4) == get_u32(blob->data + blob->size - 4);
    if (ok && info)
    {
        *info = (rg_backup_info_t){.time = get_u32(blob->data + 40)};
        memcpy(info->version, blob->data + 8, 32);
    }
    while (ok && next_file(blob, &pos, &name, &size))
    {
        files++;
        ok = name[0] && name[0] != '.' && !strpbrk(name, "/\\:");
        if (info && strcasecmp(name, "wifi.json") == 0)
            info->wifi = true;
    }
    if (ok && files > 0 && files == (int)get_u32(blob->data + 44) && pos == blob->size - 4)
    {
        if (info)
            info->files = files;
        return NULL;
    }
    free(blob->data);
    *blob = (blob_t){0};
    return "The backup is damaged.";
}

const char *rg_backup_check(const char *path, rg_backup_info_t *info)
{
    blob_t blob;
    const char *error = load(path, &blob, info);
    free(blob.data);
    return error;
}

const char *rg_backup_make(const char *path, const char *config_dir, const char *version, uint32_t time)
{
    const char *error = NULL;
    char file[PATH_SIZE], temp[PATH_SIZE];
    uint8_t header[HEADER_SIZE] = MAGIC, number[4];
    blob_t blob = {0};
    uint32_t files = 0;

    strncpy((char *)header + 8, version, 31);
    put_u32(header + 40, time);
    if (!append(&blob, header, sizeof(header)))
        return "Out of memory.";

    DIR *dir = opendir(config_dir);
    for (struct dirent *entry; dir && !error && (entry = readdir(dir));)
    {
        blob_t data;
        if (!wanted(config_dir, entry->d_name, file))
            continue;
        if (!read_whole(file, &data))
        {
            error = "A settings file could not be read.";
            break;
        }
        put_u32(number, data.size);
        if (++files > MAX_FILES || !append(&blob, entry->d_name, strlen(entry->d_name) + 1) || !append(&blob, number, 4) ||
            !append(&blob, data.data, data.size))
            error = "The settings are too large for a backup.";
        free(data.data);
    }
    if (dir)
        closedir(dir);
    if (!error && files == 0)
        error = NOTHING;
    if (!error)
    {
        put_u32(blob.data + 44, files);
        put_u32(number, rg_crc32(0, blob.data, blob.size));
        snprintf(temp, sizeof(temp), "%s.new", path);
        if (!append(&blob, number, 4))
            error = "Out of memory.";
        else if (!write_whole(temp, blob.data, blob.size))
        {
            remove(temp);
            error = "The card is full or could not be written.";
        }
        else if (remove(path), rename(temp, path) != 0)
            error = "The card could not be written.";
    }
    free(blob.data);
    return error;
}

const char *rg_backup_restore(const char *path, const char *config_dir, const char *undo_path, const char *version, uint32_t time)
{
    blob_t blob;
    const char *error = load(path, &blob, NULL);
    if (error)
        return error;

    error = rg_backup_make(undo_path, config_dir, version, time);
    if (error && error != NOTHING)
    {
        free(blob.data);
        return error;
    }
    error = NULL;

    char file[PATH_SIZE];
    const char *name;
    uint32_t size;
    size_t pos = HEADER_SIZE;
    mkdir(config_dir, 0777);
    for (const uint8_t *data; !error && (data = next_file(&blob, &pos, &name, &size));)
    {
        if (snprintf(file, sizeof(file), "%s/%s", config_dir, name) >= (int)sizeof(file) || !write_whole(file, data, size))
            error = "Not all settings could be written.\nThe backup is still good, try again.";
    }

    // Settings made after the backup. A folder is read again after each delete, that is safe on every file system.
    for (bool again = !error; again;)
    {
        again = false;
        DIR *dir = opendir(config_dir);
        for (struct dirent *entry; dir && !again && (entry = readdir(dir));)
        {
            if (!wanted(config_dir, entry->d_name, file))
                continue;
            bool known = false;
            for (pos = HEADER_SIZE; !known && next_file(&blob, &pos, &name, &size);)
                known = strcasecmp(name, entry->d_name) == 0;
            again = !known;
        }
        if (dir)
            closedir(dir);
        if (again && remove(file) != 0)
            break;
    }
    free(blob.data);
    return error;
}
