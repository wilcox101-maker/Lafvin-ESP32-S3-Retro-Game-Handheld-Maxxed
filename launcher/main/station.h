#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Station lists and the stream format of internet radio. No retro-go calls in here, so that tools/tests/test_station.c can
// run it on a PC.

#define STATION_MAX 64

typedef struct
{
    char *name; // may be NULL
    char *url;
} station_t;

// Reads the text of an .m3u or .pls file. The names and addresses point into text, which is changed. Returns how many.
int station_parse_list(char *text, station_t *stations, int max);

// Takes the song titles out of a stream ("ICY" metadata): after every interval bytes of sound comes one byte, and 16
// times that many bytes of text such as StreamTitle='Artist - Song';
typedef struct
{
    int interval; // 0 = there are none
    int until_text, text_left, text_size;
    char text[256];
    char title[128]; // the newest one
    bool new_title;  // set when it changes, for the caller to clear
} icy_t;

void icy_reset(icy_t *icy, int interval);
size_t icy_filter(icy_t *icy, uint8_t *data, size_t size); // in place, returns how many bytes of sound are left
