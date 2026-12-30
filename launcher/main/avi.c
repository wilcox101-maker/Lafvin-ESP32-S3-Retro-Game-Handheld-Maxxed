// Layout per Microsoft's "AVI RIFF File Reference" and the OpenDML AVI file format extensions 1.02. ffmpeg writes a
// plain index (idx1) for files under 1 GB and OpenDML indexes (indx, ix00) above that.
#include "avi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FCC(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 8 | (uint32_t)(c) << 16 | (uint32_t)(d) << 24)
#define MAX_SEGMENTS 32

typedef struct
{
    uint32_t offset; // of the ix00 chunk
    uint32_t frames;
} segment_t;

struct avi_s
{
    FILE *fp;
    avi_info_t info;
    uint32_t file_size;   // FAT32 files end below 4 GB
    uint32_t next;        // where the chunk after this one starts
    uint32_t movi;        // of the word "movi": idx1 counts from here
    uint32_t idx1, idx1_count;
    int video_stream, audio_stream;
    segment_t segments[MAX_SEGMENTS];
    int segments_count;
};

static uint32_t u32(const uint8_t *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

static int u16(const uint8_t *p)
{
    return p[0] | p[1] << 8;
}

static bool read_at(avi_t *avi, uint32_t offset, void *buffer, size_t size)
{
    // fseek takes a signed 32 bit offset on the kit
    if (offset >= avi->file_size)
        return false;
    if (offset <= 0x7FFFFFFF)
    {
        if (fseek(avi->fp, offset, SEEK_SET) != 0)
            return false;
    }
    else if (fseek(avi->fp, 0x7FFFFFFF, SEEK_SET) != 0 || fseek(avi->fp, offset - 0x7FFFFFFF, SEEK_CUR) != 0)
        return false;
    return fread(buffer, 1, size, avi->fp) == size;
}

static void read_stream_header(avi_t *avi, uint32_t pos, uint32_t end, int stream)
{
    uint8_t head[8], data[56];
    uint32_t type = 0;
    while (pos + 8 <= end && read_at(avi, pos, head, 8))
    {
        const uint32_t size = u32(head + 4);
        if (size > end - pos - 8)
            break;
        const size_t len = size < sizeof(data) ? size : sizeof(data);
        memset(data, 0, sizeof(data));
        if (len && !read_at(avi, pos + 8, data, len))
            break;
        if (u32(head) == FCC('s', 't', 'r', 'h'))
        {
            type = u32(data);
            if (type == FCC('v', 'i', 'd', 's') && avi->video_stream < 0)
            {
                avi->info.scale = u32(data + 20);
                avi->info.rate = u32(data + 24);
                avi->info.frames = u32(data + 32) & 0x7FFFFFFF;
            }
        }
        else if (u32(head) == FCC('s', 't', 'r', 'f') && type == FCC('v', 'i', 'd', 's') && avi->video_stream < 0)
        {
            const uint32_t codec = u32(data + 16);
            if (codec == FCC('M', 'J', 'P', 'G') || codec == FCC('m', 'j', 'p', 'g'))
            {
                avi->video_stream = stream;
                avi->info.width = (int)u32(data + 4);
                avi->info.height = abs((int)u32(data + 8));
            }
        }
        else if (u32(head) == FCC('s', 't', 'r', 'f') && type == FCC('a', 'u', 'd', 's') && avi->audio_stream < 0)
        {
            const int format = u16(data), channels = u16(data + 2), rate = (int)u32(data + 4), bits = u16(data + 14);
            const bool good_pcm = format == 1 && bits == 16 && (channels == 1 || channels == 2);
            if ((good_pcm || format == 0x55) && rate >= 8000 && rate <= 48000)
            {
                avi->audio_stream = stream;
                avi->info.audio_format = format;
                avi->info.audio_channels = channels;
                avi->info.audio_rate = rate;
            }
        }
        else if (u32(head) == FCC('i', 'n', 'd', 'x') && stream == avi->video_stream && size >= 24 && data[3] == 0)
        {
            const int count = (int)u32(data + 4);
            for (int i = 0; i < count && i < MAX_SEGMENTS && 24 + (uint32_t)i * 16 + 16 <= size; i++)
            {
                uint8_t entry[16];
                if (!read_at(avi, pos + 8 + 24 + i * 16, entry, 16) || u32(entry + 4) != 0)
                    break;
                avi->segments[avi->segments_count++] = (segment_t){u32(entry), u32(entry + 12)};
            }
        }
        pos += 8 + size + (size & 1);
    }
}

avi_t *avi_open(const char *path, const char **reason)
{
    uint8_t head[12];
    avi_t *avi = calloc(1, sizeof(avi_t));
    const char *dummy;
    reason = reason ? reason : &dummy;
    *reason = "Not enough memory";
    if (!avi)
        return NULL;
    avi->video_stream = avi->audio_stream = -1;

    *reason = "The file can't be read";
    avi->fp = fopen(path, "rb");
    if (!avi->fp || fseek(avi->fp, 0, SEEK_END) != 0)
        goto fail;
    avi->file_size = (uint32_t)ftell(avi->fp);

    *reason = "This is not an AVI file";
    if (!read_at(avi, 0, head, 12) || u32(head) != FCC('R', 'I', 'F', 'F') || u32(head + 8) != FCC('A', 'V', 'I', ' '))
        goto fail;

    // Top level: LIST hdrl, LIST movi, idx1, and others that don't matter here
    uint32_t pos = 12;
    int stream = 0;
    while (pos < avi->file_size && read_at(avi, pos, head, 12))
    {
        const uint32_t id = u32(head), size = u32(head + 4), type = u32(head + 8);
        if (id == FCC('L', 'I', 'S', 'T') && type == FCC('h', 'd', 'r', 'l'))
        {
            pos += 12; // step into it
            continue;
        }
        if (id == FCC('L', 'I', 'S', 'T') && type == FCC('s', 't', 'r', 'l'))
            read_stream_header(avi, pos + 12, size > avi->file_size - pos ? avi->file_size : pos + 8 + size, stream++);
        else if (id == FCC('L', 'I', 'S', 'T') && type == FCC('m', 'o', 'v', 'i') && !avi->movi)
            avi->movi = pos + 8;
        else if (id == FCC('i', 'd', 'x', '1'))
        {
            avi->idx1 = pos + 8;
            avi->idx1_count = size / 16;
        }
        if (id == FCC('R', 'I', 'F', 'F') || size > avi->file_size - pos)
            break;
        pos += 8 + size + (size & 1);
    }

    *reason = "Only Motion JPEG video\ncan be played";
    if (avi->video_stream < 0 || !avi->movi)
        goto fail;
    *reason = "The file is damaged";
    if (!avi->info.rate || !avi->info.scale || avi->info.width <= 0 || avi->info.height <= 0)
        goto fail;
    if (avi->segments_count)
    {
        avi->info.frames = 0;
        for (int i = 0; i < avi->segments_count; i++)
            avi->info.frames += avi->segments[i].frames & 0xFFFFFF;
    }
    avi->next = avi->movi + 4;
    *reason = NULL;
    return avi;

fail:
    avi_close(avi);
    return NULL;
}

const avi_info_t *avi_info(const avi_t *avi)
{
    return &avi->info;
}

// 1 = our video, 2 = our audio, 0 = something else
static int chunk_kind(const avi_t *avi, uint32_t id)
{
    const int a = (id & 0xFF) - '0', b = ((id >> 8) & 0xFF) - '0', type = id >> 16;
    if (a < 0 || a > 9 || b < 0 || b > 9)
        return 0;
    if (a * 10 + b == avi->video_stream && (type == ('d' | 'c' << 8) || type == ('d' | 'b' << 8)))
        return 1;
    if (a * 10 + b == avi->audio_stream && type == ('w' | 'b' << 8))
        return 2;
    return 0;
}

avi_chunk_t avi_next(avi_t *avi, size_t *size)
{
    uint8_t head[8];
    while (avi->next < avi->file_size && read_at(avi, avi->next, head, 8))
    {
        const uint32_t id = u32(head), len = u32(head + 4);
        if (id == FCC('L', 'I', 'S', 'T') || id == FCC('R', 'I', 'F', 'F')) // step into groups and later segments
        {
            avi->next += 12;
            continue;
        }
        if (len > avi->file_size - avi->next)
            break;
        avi->next += 8 + len + (len & 1);
        const int kind = chunk_kind(avi, id);
        if (kind)
        {
            *size = len;
            return kind == 1 ? AVI_VIDEO : AVI_AUDIO;
        }
    }
    *size = 0;
    return AVI_END;
}

bool avi_read(avi_t *avi, void *buffer, size_t size)
{
    return fread(buffer, 1, size, avi->fp) == size;
}

int avi_seek(avi_t *avi, int frame)
{
    uint8_t entry[16];
    if (frame < 0)
        frame = 0;
    if (avi->info.frames > 0 && frame >= avi->info.frames)
        frame = avi->info.frames - 1;

    int first = 0;
    for (int i = 0; i < avi->segments_count; i++)
    {
        const int count = avi->segments[i].frames & 0xFFFFFF;
        if (frame < first + count)
        {
            // ix00: 8 byte chunk header, 24 byte index header with the base offset at 12, then 8 bytes a picture
            uint8_t head[32];
            if (!read_at(avi, avi->segments[i].offset, head, 32)
                || !read_at(avi, avi->segments[i].offset + 32 + (frame - first) * 8, entry, 8))
                return -1;
            avi->next = u32(head + 20) + u32(entry) - 8;
            return frame;
        }
        first += count;
    }

    // idx1 lists the chunks of all streams in file order. Pictures and sound alternate evenly, so the picture's place
    // in the list follows from its number.
    if (!avi->idx1_count || avi->info.frames <= 0)
        return -1;
    uint32_t index = (uint32_t)((uint64_t)avi->idx1_count * frame / avi->info.frames);
    for (; index < avi->idx1_count && read_at(avi, avi->idx1 + index * 16, entry, 16); index++)
    {
        if (chunk_kind(avi, u32(entry)) != 1)
            continue;
        // Most files count from "movi", some from the start of the file
        uint8_t head[4];
        const uint32_t offset = u32(entry + 8);
        if (read_at(avi, avi->movi + offset, head, 4) && u32(head) == u32(entry))
            avi->next = avi->movi + offset;
        else if (read_at(avi, offset, head, 4) && u32(head) == u32(entry))
            avi->next = offset;
        else
            return -1;
        return frame;
    }
    return -1;
}

void avi_close(avi_t *avi)
{
    if (avi && avi->fp)
        fclose(avi->fp);
    free(avi);
}
