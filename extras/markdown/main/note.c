// MIT licence, see extras/LICENCE.txt.
#include "note.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#define DRAFT APP_DATA "/markdown-draft.txt"

bool note_is_name(const char *name)
{
    const char *dot = strrchr(name, '.');
    return name[0] != '.' && dot && (strcasecmp(dot, ".md") == 0 || strcasecmp(dot, ".markdown") == 0 || strcasecmp(dot, ".txt") == 0);
}

static bool make_room(note_t *note, size_t length)
{
    if (length > NOTE_MAX)
        return false;
    if (length < note->size)
        return true;
    size_t size = length + 32 * 1024;
    size = size > NOTE_MAX + 1 ? NOTE_MAX + 1 : size;
    char *text = plat_alloc(size);
    if (!text)
        return false;
    if (note->text)
        memcpy(text, note->text, note->length + 1);
    free(note->text);
    note->text = text;
    note->size = size;
    return true;
}

// Takes over text that card_load() has read
static const char *take(note_t *note, char *data, size_t length)
{
    size_t out = 0, pairs = 0, ends = 0;
    char *text = data;
    if (length >= 3 && memcmp(text, "\xEF\xBB\xBF", 3) == 0)
    {
        note->bom = true;
        text += 3;
        length -= 3;
    }
    for (size_t i = 0; i < length; i++)
    {
        if (!text[i])
            return "This is not a text file, or not one in UTF-8.";
        ends += text[i] == '\n';
        pairs += text[i] == '\r' && i + 1 < length && text[i + 1] == '\n';
    }
    note->crlf = ends && pairs == ends; // a mixture stays as it is
    if (length - (note->crlf ? pairs : 0) > NOTE_MAX)
        return "This file is too long: 512 KB is the most.";
    if (!make_room(note, length - (note->crlf ? pairs : 0)))
        return "Not enough memory.";
    for (size_t i = 0; i < length; i++)
        if (!(note->crlf && text[i] == '\r' && i + 1 < length && text[i + 1] == '\n'))
            note->text[out++] = text[i];
    note->text[out] = 0;
    note->length = out;
    return NULL;
}

const char *note_open(note_t *note, const char *path)
{
    struct stat info;
    memset(note, 0, sizeof(*note));
    if (strlen(path) >= sizeof(note->path))
        return "The name is too long.";
    strcpy(note->path, path);
    if (stat(path, &info) == 0 && S_ISREG(info.st_mode) && info.st_size == 0)
        return make_room(note, 0) ? NULL : "Not enough memory.";
    size_t length = 0;
    if (stat(path, &info) == 0 && info.st_size > 2 * NOTE_MAX + 3)
        return "This file is too long: 512 KB is the most.";
    char *data = card_load(path, &length, 2 * NOTE_MAX + 3);
    if (!data)
        return "The file can't be read.";
    const char *error = take(note, data, length);
    free(data);
    if (error)
        note_close(note);
    return error;
}

bool note_new(note_t *note)
{
    memset(note, 0, sizeof(*note));
    return make_room(note, 0);
}

void note_close(note_t *note)
{
    free(note->text);
    memset(note, 0, sizeof(*note));
}

bool note_change(note_t *note, size_t at, size_t remove, const char *text, size_t length)
{
    if (at > note->length || remove > note->length - at || !make_room(note, note->length - remove + length))
        return false;
    memmove(note->text + at + length, note->text + at + remove, note->length - at - remove + 1);
    memcpy(note->text + at, text, length);
    note->length += length - remove;
    note->changed = true;
    return true;
}

static bool name_note(note_t *note, const char *folder)
{
    char name[40];
    size_t used = 0;
    const char *c = note->text;
    while (*c && !(*c >= 'a' && *c <= 'z') && !(*c >= 'A' && *c <= 'Z') && !(*c >= '0' && *c <= '9'))
        c++;
    if (strncasecmp(c, "x] ", 3) == 0) // a ticked box
        c += 3;
    for (; *c && *c != '\n' && used < 32; c++)
    {
        const char low = *c >= 'A' && *c <= 'Z' ? *c + 32 : *c;
        if ((low >= 'a' && low <= 'z') || (low >= '0' && low <= '9'))
            name[used++] = low;
        else if (used && name[used - 1] != '-' && low != '\'')
            name[used++] = '-';
    }
    while (used && name[used - 1] == '-')
        used--;
    name[used] = 0;
    for (int i = 1; i < 1000; i++)
    {
        char other[PATH_SIZE + 8];
        char path[PATH_SIZE];
        char number[8] = "";
        if (i > 1)
            snprintf(number, sizeof(number), "-%d", i);
        if (snprintf(path, sizeof(path), "%s/%s%s.md", folder, used ? name : "note", number) >= (int)sizeof(path))
            return false;
        snprintf(other, sizeof(other), "%s.new", path);
        if (!card_exists(path) && !card_exists(other))
        {
            strcpy(note->path, path);
            return true;
        }
    }
    return false;
}

bool note_save(note_t *note, const char *folder)
{
    const bool new = !note->path[0];
    if (new && !name_note(note, folder))
        return false;
    size_t size = note->length + 3, out = 0;
    for (size_t i = 0; note->crlf && i < note->length; i++)
        size += note->text[i] == '\n';
    char *data = plat_alloc(size + 1);
    if (data)
    {
        if (note->bom)
            memcpy(data, "\xEF\xBB\xBF", out = 3);
        for (size_t i = 0; i < note->length; i++)
        {
            if (note->crlf && note->text[i] == '\n')
                data[out++] = '\r';
            data[out++] = note->text[i];
        }
    }
    const bool ok = data && card_save(note->path, data, out);
    free(data);
    if (ok)
        note->changed = false;
    else if (new)
        note->path[0] = 0;
    return ok;
}

void note_repair(const char *folder)
{
    char name[PATH_SIZE], from[2 * PATH_SIZE], to[2 * PATH_SIZE];
    for (int round = 0; round < 100; round++) // one at a time: a folder that changes while it is read may skip some
    {
        bool found = false;
        DIR *dir = opendir(folder);
        for (struct dirent *entry; dir && !found && (entry = readdir(dir));)
        {
            const size_t length = strlen(entry->d_name);
            if (length < 5 || length >= sizeof(name) || strcmp(entry->d_name + length - 4, ".new") != 0)
                continue;
            snprintf(name, sizeof(name), "%.*s", (int)length - 4, entry->d_name);
            snprintf(from, sizeof(from), "%s/%s", folder, entry->d_name);
            snprintf(to, sizeof(to), "%s/%s", folder, name);
            found = note_is_name(name) && !card_exists(to);
        }
        if (dir)
            closedir(dir);
        if (!found || rename(from, to) != 0)
            return;
    }
}

// ---- Draft: one line about the note, then its text ----

void draft_save(const note_t *note)
{
    char *data = plat_alloc(note->length + PATH_SIZE + 32);
    if (!data)
        return;
    const int head = snprintf(data, PATH_SIZE + 32, "draft %d %d %s\n", note->crlf, note->bom, note->path);
    memcpy(data + head, note->text, note->length);
    card_save(DRAFT, data, head + note->length);
    free(data);
}

bool draft_exists(void)
{
    return card_exists(DRAFT) || card_exists(DRAFT ".new");
}

void draft_remove(void)
{
    remove(DRAFT);
    remove(DRAFT ".new");
}

bool draft_load(note_t *note)
{
    size_t length = 0;
    char *data = card_load(DRAFT, &length, NOTE_MAX + PATH_SIZE + 32);
    memset(note, 0, sizeof(*note));
    char *end = data ? memchr(data, '\n', length) : NULL;
    bool ok = end && strncmp(data, "draft ", 6) == 0 && end - data >= 10 && end - data - 10 < PATH_SIZE;
    if (ok)
    {
        *end = 0;
        const char *path = data + 10;
        // The draft is a file on the card like any other: it can't send the text out of the notes' folder
        const char *name = strrchr(path, '/');
        ok = !*path || (strncmp(path, NOTES "/", strlen(NOTES) + 1) == 0 && !strstr(path, "/../") && note_is_name(name + 1));
        if (ok)
        {
            const bool crlf = data[6] == '1', bom = data[8] == '1';
            ok = take(note, end + 1, length - (end + 1 - data)) == NULL;
            strcpy(note->path, path);
            note->crlf = crlf;
            note->bom = bom;
            note->changed = true;
        }
    }
    free(data);
    if (!ok)
        note_close(note);
    return ok;
}
