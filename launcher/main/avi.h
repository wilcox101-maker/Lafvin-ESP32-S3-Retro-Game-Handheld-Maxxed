#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Reads AVI files with Motion JPEG pictures and MP3 or PCM sound. No retro-go calls in here (tools/tests/test_avi.c).

typedef enum
{
    AVI_END,   // end of the file, or it is damaged from here on
    AVI_VIDEO, // a JPEG picture; size 0 means "show the last one again"
    AVI_AUDIO,
} avi_chunk_t;

typedef struct
{
    int width, height;
    int frames;            // may be 0 when the file doesn't say
    uint32_t rate, scale;  // rate / scale = pictures a second
    int audio_format;      // 0 = no sound we can play, 1 = 16 bit PCM, 0x55 = MP3
    int audio_channels, audio_rate;
} avi_info_t;

typedef struct avi_s avi_t;

// Returns NULL when it can't be played; reason then says why, in plain words
avi_t *avi_open(const char *path, const char **reason);
const avi_info_t *avi_info(const avi_t *avi);
// Finds the next picture or piece of sound. Read it with avi_read(), or call avi_next() again to step over it.
avi_chunk_t avi_next(avi_t *avi, size_t *size);
bool avi_read(avi_t *avi, void *buffer, size_t size);
// Goes to about this picture. Returns the number of the picture that comes next, or -1 if the file has no index.
int avi_seek(avi_t *avi, int frame);
void avi_close(avi_t *avi);
