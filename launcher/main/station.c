#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "station.h"

static bool is_url(const char *s)
{
    return strncasecmp(s, "http://", 7) == 0 || strncasecmp(s, "https://", 8) == 0;
}

int station_parse_list(char *text, station_t *stations, int max)
{
    int count = 0;
    char *name = NULL; // from the line before (m3u)
    int pls[STATION_MAX];

    if (max > STATION_MAX)
        max = STATION_MAX;
    if (strncmp(text, "\xEF\xBB\xBF", 3) == 0) // byte order mark
        text += 3;

    for (char *line = strtok(text, "\r\n"); line; line = strtok(NULL, "\r\n"))
    {
        while (*line == ' ' || *line == '\t')
            line++;
        for (char *end = line + strlen(line); end > line && (end[-1] == ' ' || end[-1] == '\t');)
            *--end = 0;

        char *equals = strchr(line, '=');
        if (strncasecmp(line, "#EXTINF:", 8) == 0)
        {
            char *comma = strchr(line, ',');
            name = comma && comma[1] ? comma + 1 : NULL;
        }
        else if (strncasecmp(line, "File", 4) == 0 && equals && is_url(equals + 1) && count < max)
        {
            pls[count] = atoi(line + 4);
            stations[count++] = (station_t){NULL, equals + 1};
        }
        else if (strncasecmp(line, "Title", 5) == 0 && equals && equals[1])
        {
            for (int i = 0; i < count; i++)
                if (!stations[i].name && pls[i] == atoi(line + 5))
                    stations[i].name = equals + 1;
        }
        else if (is_url(line) && count < max)
        {
            pls[count] = -1;
            stations[count++] = (station_t){name, line};
            name = NULL;
        }
    }
    return count;
}

int station_parse_catalogue(char *text, listed_station_t *stations, int max)
{
    const char *genre = NULL, *name = NULL;
    int count = 0;

    for (char *line = strtok(text, "\r\n"); line && count < max; line = strtok(NULL, "\r\n"))
    {
        if (strncmp(line, "#EXTGRP:", 8) == 0)
            genre = line[8] && strlen(line + 8) < 32 ? line + 8 : NULL;
        else if (strncmp(line, "#EXTINF:", 8) == 0)
        {
            const char *comma = strchr(line, ',');
            name = comma && comma[1] && strlen(comma + 1) < 64 ? comma + 1 : NULL;
        }
        else if (line[0] != '#')
        {
            if (genre && name && is_url(line) && strlen(line) < 256)
                stations[count++] = (listed_station_t){genre, name, line};
            name = NULL;
        }
    }
    return count;
}

void station_file_name(const char *name, char *out, size_t size)
{
    size_t length = 0;
    for (; *name && length + 1 < size; name++)
        out[length++] = (uint8_t)*name < ' ' || (uint8_t)*name > '~' || strchr("\\/:*?\"<>|", *name) ? '-' : *name;
    while (length > 0 && (out[length - 1] == ' ' || out[length - 1] == '.')) // FAT drops these
        length--;
    if (length == 0 || out[0] == '.') // a dot in front hides a file
        out[0] = '-', length = length ? length : 1;
    out[length] = 0;
}

void icy_reset(icy_t *icy, int interval)
{
    memset(icy, 0, sizeof(*icy));
    icy->interval = icy->until_text = interval > 0 ? interval : 0;
}

static void read_title(icy_t *icy)
{
    char title[sizeof(icy->title)];
    const int length = icy->text_size < (int)sizeof(icy->text) ? icy->text_size : (int)sizeof(icy->text) - 1;
    icy->text[length] = 0;
    char *start = strstr(icy->text, "StreamTitle='");
    if (!start)
        return;
    start += 13;
    char *end = strstr(start, "';"); // a title may hold a ' of its own
    if (end)
        *end = 0;
    snprintf(title, sizeof(title), "%.*s", (int)sizeof(title) - 1, start);
    if (strcmp(title, icy->title) != 0)
    {
        strcpy(icy->title, title);
        icy->new_title = true;
    }
}

size_t icy_filter(icy_t *icy, uint8_t *data, size_t size)
{
    size_t kept = 0;
    if (!icy->interval)
        return size;
    for (size_t pos = 0; pos < size;)
    {
        if (icy->text_left > 0)
        {
            if (icy->text_size < (int)sizeof(icy->text) - 1)
                icy->text[icy->text_size] = data[pos];
            icy->text_size++;
            pos++;
            if (--icy->text_left == 0)
                read_title(icy);
        }
        else if (icy->until_text == 0)
        {
            icy->text_left = data[pos++] * 16;
            icy->text_size = 0;
            icy->until_text = icy->interval;
        }
        else
        {
            const size_t part = (size_t)icy->until_text < size - pos ? (size_t)icy->until_text : size - pos;
            memmove(data + kept, data + pos, part);
            kept += part;
            pos += part;
            icy->until_text -= part;
        }
    }
    return kept;
}
