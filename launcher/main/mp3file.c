#include "mp3file.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// One file plays at a time, so the decoder's working memory is one pointer for the whole program
static void *mp3_scratch;
#define MINIMP3_SCRATCH mp3_scratch
#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"

#define READ_SIZE   (16 * 1024) // several frames; the largest frame is 1,441 bytes (320 kbit/s at 32 kHz: 1,440 + padding)
#define REFILL_AT   (4 * 1024)
#define MAX_GARBAGE (256 * 1024) // give up on a file with this much in a row that isn't MP3

struct mp3file_s
{
    FILE *fp;
    long audio_start, audio_end;
    mp3file_info_t info;
    mp3dec_t decoder;
    uint8_t *buffer;
    int pos, len;
    bool eof;
};

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

static uint32_t syncsafe32(const uint8_t *p)
{
    return ((p[0] & 0x7F) << 21) | ((p[1] & 0x7F) << 14) | ((p[2] & 0x7F) << 7) | (p[3] & 0x7F);
}

static size_t put_utf8(char *out, size_t pos, size_t size, uint32_t c)
{
    uint8_t tmp[4];
    int n;
    if (c < 0x20)
        return pos;
    if (c < 0x80)
        tmp[0] = c, n = 1;
    else if (c < 0x800)
        tmp[0] = 0xC0 | (c >> 6), tmp[1] = 0x80 | (c & 0x3F), n = 2;
    else if (c < 0x10000)
        tmp[0] = 0xE0 | (c >> 12), tmp[1] = 0x80 | ((c >> 6) & 0x3F), tmp[2] = 0x80 | (c & 0x3F), n = 3;
    else
        tmp[0] = 0xF0 | (c >> 18), tmp[1] = 0x80 | ((c >> 12) & 0x3F), tmp[2] = 0x80 | ((c >> 6) & 0x3F),
        tmp[3] = 0x80 | (c & 0x3F), n = 4;
    if (pos + n >= size)
        return pos;
    memcpy(out + pos, tmp, n);
    return pos + n;
}

// ID3v2 text: the first byte names the encoding (0 Latin-1, 1 UTF-16 with BOM, 2 UTF-16BE, 3 UTF-8)
static void copy_text(char *out, size_t size, const uint8_t *data, size_t len)
{
    size_t pos = 0;
    if (len < 2)
        return;
    int encoding = *data++;
    len--;
    if (encoding == 1 || encoding == 2)
    {
        bool little = false;
        if (len >= 2 && ((data[0] == 0xFF && data[1] == 0xFE) || (data[0] == 0xFE && data[1] == 0xFF)))
        {
            little = data[0] == 0xFF;
            data += 2, len -= 2;
        }
        for (size_t i = 0; i + 1 < len; i += 2)
        {
            uint32_t c = little ? (data[i] | (data[i + 1] << 8)) : ((data[i] << 8) | data[i + 1]);
            if (c == 0)
                break;
            if (c >= 0xD800 && c < 0xDC00 && i + 3 < len)
            {
                uint32_t low = little ? (data[i + 2] | (data[i + 3] << 8)) : ((data[i + 2] << 8) | data[i + 3]);
                if (low >= 0xDC00 && low < 0xE000)
                {
                    c = 0x10000 + ((c - 0xD800) << 10) + (low - 0xDC00);
                    i += 2;
                }
            }
            if (c >= 0xD800 && c < 0xE000) // half of a pair
                c = '?';
            pos = put_utf8(out, pos, size, c);
        }
    }
    else if (encoding == 3)
    {
        while (len > 0 && *data)
        {
            // Copy whole characters only, and only well-formed ones
            int n = *data < 0x80 ? 1 : (*data & 0xE0) == 0xC0 ? 2 : (*data & 0xF0) == 0xE0 ? 3 : (*data & 0xF8) == 0xF0 ? 4 : 0;
            bool good = n && (size_t)n <= len;
            for (int i = 1; good && i < n; i++)
                good = (data[i] & 0xC0) == 0x80;
            if (!good)
            {
                pos = put_utf8(out, pos, size, '?');
                data++, len--;
                continue;
            }
            if (pos + n >= size)
                break;
            if (*data >= 0x20)
            {
                memcpy(out + pos, data, n);
                pos += n;
            }
            data += n, len -= n;
        }
    }
    else
    {
        for (size_t i = 0; i < len && data[i]; i++)
            pos = put_utf8(out, pos, size, data[i]);
    }
    out[pos] = 0;
}

// Reads title and artist from an ID3v2.2, 2.3 or 2.4 tag and returns where the tag ends.
// Pictures in the tag are stepped over, never loaded.
static long read_id3v2(FILE *fp, mp3file_info_t *info)
{
    uint8_t head[10], text[256];
    if (fseek(fp, 0, SEEK_SET) != 0 || fread(head, 10, 1, fp) != 1 || memcmp(head, "ID3", 3) != 0)
        return 0;

    const int version = head[3];
    const long end = 10 + (long)syncsafe32(head + 6);
    const long after = end + ((head[5] & 0x10) ? 10 : 0); // a footer repeats the header
    const int frame_head = version == 2 ? 6 : 10;
    long pos = 10;

    if (version < 2 || version > 4 || (head[5] & 0x80)) // whole-tag unsynchronisation: skip the names
        return after;
    if ((head[5] & 0x40) && version >= 3)
    {
        uint8_t ext[4];
        if (fread(ext, 4, 1, fp) != 1)
            return after;
        pos += version == 4 ? (long)syncsafe32(ext) : 4 + (long)(be32(ext) & 0xFFFFFFF);
    }

    while (pos >= 10 && pos + frame_head <= end)
    {
        if (fseek(fp, pos, SEEK_SET) != 0 || fread(head, frame_head, 1, fp) != 1 || head[0] == 0)
            break;
        long size = version == 2 ? ((long)head[3] << 16 | head[4] << 8 | head[5])
                  : version == 3 ? (long)(be32(head + 4) & 0xFFFFFFF) : (long)syncsafe32(head + 4);
        if (size <= 0 || size > end - pos - frame_head)
            break;
        char *out = NULL;
        if (!memcmp(head, version == 2 ? "TT2" : "TIT2", version == 2 ? 3 : 4))
            out = info->title;
        else if (!memcmp(head, version == 2 ? "TP1" : "TPE1", version == 2 ? 3 : 4))
            out = info->artist;
        if (out && (version == 2 || head[9] == 0)) // no flags: not compressed or encrypted
        {
            size_t len = size < (long)sizeof(text) ? (size_t)size : sizeof(text);
            if (fread(text, len, 1, fp) == 1)
                copy_text(out, sizeof(info->title), text, len);
        }
        if (info->title[0] && info->artist[0])
            break;
        pos += frame_head + size;
    }
    return after;
}

static void refill(mp3file_t *mp3)
{
    if (mp3->eof || mp3->len - mp3->pos >= REFILL_AT)
        return;
    memmove(mp3->buffer, mp3->buffer + mp3->pos, mp3->len - mp3->pos);
    mp3->len -= mp3->pos;
    mp3->pos = 0;
    long left = mp3->audio_end - ftell(mp3->fp);
    size_t want = READ_SIZE - mp3->len;
    if (left < (long)want)
        want = left > 0 ? left : 0;
    size_t got = want ? fread(mp3->buffer + mp3->len, 1, want, mp3->fp) : 0;
    mp3->len += got;
    if (got == 0)
        mp3->eof = true;
}

// The first frame of a VBR file (and of many others) holds no music but the number of frames
static int count_from_info_frame(const uint8_t *frame, int size, int *samples_per_frame)
{
    const bool mpeg1 = frame[1] & 8, mono = (frame[3] & 0xC0) == 0xC0;
    const int xing = 4 + (mpeg1 ? (mono ? 17 : 32) : (mono ? 9 : 17));
    *samples_per_frame = mpeg1 ? 1152 : 576;
    if (((frame[1] >> 1) & 3) != 1) // Layer 3 only
        return -1;
    if (size >= xing + 12 && (!memcmp(frame + xing, "Xing", 4) || !memcmp(frame + xing, "Info", 4)))
        return (frame[xing + 7] & 1) ? (int)(be32(frame + xing + 8) & 0x7FFFFFFF) : 0;
    if (size >= 36 + 18 && !memcmp(frame + 36, "VBRI", 4))
        return (int)(be32(frame + 36 + 14) & 0x7FFFFFFF);
    return -1;
}

size_t mp3file_scratch_size(void)
{
    return sizeof(mp3dec_scratch_t);
}

mp3file_t *mp3file_open(const char *path, void *scratch)
{
    mp3file_t *mp3 = calloc(1, sizeof(mp3file_t));
    if (!mp3)
        return NULL;
    mp3_scratch = scratch;
    mp3->buffer = malloc(READ_SIZE);
    mp3->fp = fopen(path, "rb");
    if (!mp3->buffer || !mp3->fp || fseek(mp3->fp, 0, SEEK_END) != 0)
        goto fail;

    mp3->audio_end = ftell(mp3->fp);
    uint8_t tail[3];
    if (mp3->audio_end > 128 && fseek(mp3->fp, -128, SEEK_END) == 0 && fread(tail, 3, 1, mp3->fp) == 1 && !memcmp(tail, "TAG", 3))
        mp3->audio_end -= 128;

    mp3->audio_start = read_id3v2(mp3->fp, &mp3->info);
    if (mp3->audio_start >= mp3->audio_end || fseek(mp3->fp, mp3->audio_start, SEEK_SET) != 0)
        goto fail;

    // Find the first frame without taking it out of the buffer
    int16_t *pcm = malloc(MINIMP3_MAX_SAMPLES_PER_FRAME * sizeof(int16_t));
    if (!pcm)
        goto fail;
    mp3dec_frame_info_t frame = {0};
    int samples = 0;
    long skipped = 0;
    mp3dec_init(&mp3->decoder);
    while (samples == 0 && skipped < MAX_GARBAGE)
    {
        refill(mp3);
        samples = mp3dec_decode_frame(&mp3->decoder, mp3->buffer + mp3->pos, mp3->len - mp3->pos, pcm, &frame);
        if (samples || frame.frame_bytes <= 0)
            break;
        mp3->pos += frame.frame_bytes;
        skipped += frame.frame_bytes;
    }
    free(pcm);
    if (samples == 0 || frame.hz <= 0)
        goto fail;

    mp3->info.sample_rate = frame.hz;
    mp3->info.channels = frame.channels;
    mp3->info.bitrate = frame.bitrate_kbps;
    mp3->audio_start += skipped + frame.frame_offset;

    int per_frame = 0;
    int size = frame.frame_bytes - frame.frame_offset;
    int count = count_from_info_frame(mp3->buffer + mp3->pos + frame.frame_offset, size, &per_frame);
    if (count >= 0)
    {
        mp3->audio_start += size; // don't play the info frame
        mp3->pos += frame.frame_bytes;
    }
    const int64_t bytes = mp3->audio_end - mp3->audio_start;
    if (count > 0)
    {
        mp3->info.duration = (int)((int64_t)count * per_frame / frame.hz);
        if (mp3->info.duration > 0)
            mp3->info.bitrate = (int)(bytes * 8 / 1000 / mp3->info.duration);
    }
    else if (frame.bitrate_kbps > 0)
    {
        mp3->info.duration = (int)(bytes * 8 / 1000 / frame.bitrate_kbps);
    }
    mp3dec_init(&mp3->decoder);
    return mp3;

fail:
    mp3file_close(mp3);
    return NULL;
}

const mp3file_info_t *mp3file_info(const mp3file_t *mp3)
{
    return &mp3->info;
}

int mp3file_read(mp3file_t *mp3, int16_t *stereo)
{
    long skipped = 0;
    while (skipped < MAX_GARBAGE)
    {
        mp3dec_frame_info_t frame = {0};
        refill(mp3);
        int samples = mp3dec_decode_frame(&mp3->decoder, mp3->buffer + mp3->pos, mp3->len - mp3->pos, stereo, &frame);
        if (frame.frame_bytes <= 0)
            return 0;
        mp3->pos += frame.frame_bytes;
        if (samples > 0 && frame.hz == mp3->info.sample_rate)
        {
            if (frame.channels == 1)
                for (int i = samples - 1; i >= 0; i--)
                    stereo[i * 2] = stereo[i * 2 + 1] = stereo[i];
            return samples;
        }
        skipped += frame.frame_bytes;
    }
    return 0;
}

int mp3file_seek(mp3file_t *mp3, int seconds)
{
    const int duration = mp3->info.duration;
    if (duration <= 0 || seconds < 0)
        seconds = 0;
    else if (seconds > duration)
        seconds = duration;
    long offset = duration > 0 ? (long)((int64_t)(mp3->audio_end - mp3->audio_start) * seconds / duration) : 0;
    fseek(mp3->fp, mp3->audio_start + offset, SEEK_SET);
    mp3->pos = mp3->len = 0;
    mp3->eof = false;
    mp3dec_init(&mp3->decoder);
    return seconds;
}

void mp3file_close(mp3file_t *mp3)
{
    if (!mp3)
        return;
    if (mp3->fp)
        fclose(mp3->fp);
    free(mp3->buffer);
    free(mp3);
}

size_t mp3stream_size(void)
{
    return sizeof(mp3dec_t);
}

void mp3stream_init(void *stream, void *scratch)
{
    mp3_scratch = scratch;
    mp3dec_init(stream);
}

void mp3stream_reset(void *stream)
{
    mp3dec_init(stream);
}

int mp3stream_decode(void *stream, const uint8_t *data, int size, int16_t *stereo, int *sample_rate, int *used)
{
    mp3dec_frame_info_t frame = {0};
    int samples = mp3dec_decode_frame(stream, data, size, stereo, &frame);
    *used = frame.frame_bytes;
    *sample_rate = frame.hz;
    if (samples > 0 && frame.channels == 1)
        for (int i = samples - 1; i >= 0; i--)
            stereo[i * 2] = stereo[i * 2 + 1] = stereo[i];
    return samples;
}
