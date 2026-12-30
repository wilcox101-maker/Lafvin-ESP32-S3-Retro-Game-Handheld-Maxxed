#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Reads one MP3 file from the card, a frame at a time. No retro-go calls in here, so that
// tools/tests/test_mp3file.c can run it on a PC.

#define MP3FILE_MAX_FRAMES 1152 // stereo frames mp3file_read() can return at once

typedef struct mp3file_s mp3file_t;

typedef struct
{
    char title[96];  // UTF-8, empty when the file has no tag
    char artist[96];
    int sample_rate;
    int channels;
    int bitrate;     // kbit/s, the average when the file says how long it is
    int duration;    // seconds, 0 = unknown
} mp3file_info_t;

// scratch: mp3file_scratch_size() bytes of working memory, best in fast RAM. Returns NULL if it isn't an MP3 file.
mp3file_t *mp3file_open(const char *path, void *scratch);
size_t mp3file_scratch_size(void);
const mp3file_info_t *mp3file_info(const mp3file_t *mp3);
// Decodes the next piece as stereo, always at info->sample_rate. Returns the number of stereo frames, 0 at the end.
int mp3file_read(mp3file_t *mp3, int16_t *stereo);
// Jumps to about this second and returns the second it really chose
int mp3file_seek(mp3file_t *mp3, int seconds);
void mp3file_close(mp3file_t *mp3);

// The same decoder for MP3 data that comes in pieces, like the sound of a film
size_t mp3stream_size(void);
void mp3stream_init(void *stream, void *scratch); // both are the caller's memory
void mp3stream_reset(void *stream); // after a jump
// Decodes one frame from data. used: how much of it to throw away (0 = more is needed). Returns stereo frames, may be 0.
int mp3stream_decode(void *stream, const uint8_t *data, int size, int16_t *stereo, int *sample_rate, int *used);
