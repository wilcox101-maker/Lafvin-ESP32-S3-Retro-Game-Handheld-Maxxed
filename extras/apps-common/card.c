// Files on the card for the extra apps. MIT licence, see extras/LICENCE.txt.
#include "ui.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

bool card_exists(const char *path)
{
    struct stat info;
    return stat(path, &info) == 0;
}

char *card_load(const char *path, size_t *size, size_t max)
{
    char other[320];
    struct stat info;
    snprintf(other, sizeof(other), "%s.new", path);
    if (stat(path, &info) != 0) // the power went between the last two steps of card_save(), the new file is whole;
                                // or during the very first save, and it is cut short
    {
        path = other;
        if (stat(path, &info) != 0)
            return NULL;
    }
    if (!S_ISREG(info.st_mode) || info.st_size <= 0 || (size_t)info.st_size > max)
        return NULL;
    char *data = plat_alloc(info.st_size + 1);
    FILE *fp = data ? fopen(path, "rb") : NULL;
    const bool ok = fp && fread(data, 1, info.st_size, fp) == (size_t)info.st_size;
    if (fp)
        fclose(fp);
    if (!ok)
    {
        free(data);
        return NULL;
    }
    data[info.st_size] = 0;
    if (size)
        *size = info.st_size;
    return data;
}

bool card_save(const char *path, const void *data, size_t size)
{
    char other[320];
    if ((size_t)snprintf(other, sizeof(other), "%s.new", path) >= sizeof(other))
        return false;
    FILE *fp = fopen(other, "wb");
    if (!fp)
        return false;
    bool ok = fwrite(data, 1, size, fp) == size;
    ok = fflush(fp) == 0 && ok;
    ok = fsync(fileno(fp)) == 0 && ok;
    ok = fclose(fp) == 0 && ok;
    if (!ok)
    {
        remove(other); // a full card
        return false;
    }
    remove(path); // FAT can't rename over a file
    return rename(other, path) == 0;
}

bool card_folders(const char *path)
{
    char part[320];
    if (strlen(path) >= sizeof(part))
        return false;
    strcpy(part, path);
    for (char *c = part + strlen(CARD) + 1; *c; c++)
        if (*c == '/')
        {
            *c = 0;
            if (mkdir(part, 0777) != 0 && errno != EEXIST)
                return false;
            *c = '/';
        }
    return mkdir(part, 0777) == 0 || errno == EEXIST;
}

char *pool_copy(pool_t *pool, const char *text)
{
    const size_t size = strlen(text) + 1;
    if (!pool->data || size > pool->size - pool->used)
        return NULL;
    char *copy = memcpy(pool->data + pool->used, text, size);
    pool->used += size;
    return copy;
}

bool json_value(const char *json, const char *key, char *out, size_t size)
{
    const size_t length = strlen(key);
    for (const char *at = json; (at = strstr(at, key)); at += length)
    {
        if (at == json || at[-1] != '"' || at[length] != '"')
            continue;
        const char *c = at + length + 1;
        c += strspn(c, " \t\r\n");
        if (*c++ != ':')
            continue;
        c += strspn(c, " \t\r\n");
        const char *end = *c == '"' ? "\"" : ",}\r\n\t ";
        if (*c == '"')
            c++;
        const size_t used = strcspn(c, end);
        if (used == 0 || used >= size)
            return false;
        memcpy(out, c, used);
        out[used] = 0;
        return true;
    }
    return false;
}

int cfg_int(const char *cfg, const char *key, int missing)
{
    const size_t length = strlen(key);
    while (cfg && *cfg)
    {
        if (strncmp(cfg, key, length) == 0 && cfg[length] == '=')
            return atoi(cfg + length + 1);
        cfg = strchr(cfg, '\n');
        cfg = cfg ? cfg + 1 : NULL;
    }
    return missing;
}
