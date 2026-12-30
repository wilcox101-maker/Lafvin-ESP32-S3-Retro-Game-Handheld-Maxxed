#include "jpegframe.h"

#include <string.h>

#include "tjpgd.h"

typedef struct
{
    const uint8_t *data;
    size_t left;
} source_t;

// One table per colour from "brightness + colour difference" to its bits in RGB565. The index wraps instead of being
// checked, so damaged pictures show wrong colours but never read outside.
static uint16_t red[1024], green[1024], blue[1024];

void jpegframe_init(void)
{
    for (int i = 0; i < 1024; i++)
    {
        int value = i >= 700 ? i - 1024 : i; // -324 to 699
        value = value < 0 ? 0 : value > 255 ? 255 : value;
        red[i] = (value >> 3) << 11;
        green[i] = (value >> 2) << 5;
        blue[i] = value >> 3;
    }
}

static size_t read_source(JDEC *jd, uint8_t *buffer, size_t size)
{
    source_t *source = jd->device;
    if (size > source->left)
        size = source->left;
    if (buffer)
        memcpy(buffer, source->data, size);
    source->data += size;
    source->left -= size;
    return size;
}

static void draw_mcu(const JDEC *jd, uint16_t *out, int stride, int width, int height)
{
    const int blocks_x = jd->msx, shift_x = blocks_x - 1, shift_y = jd->msy - 1;
    const jd_yuv_t *const colour = jd->mcubuf + 64 * jd->msx * jd->msy;

    for (int y = 0; y < height; y++, out += stride)
    {
        const jd_yuv_t *cb = colour + (y >> shift_y) * 8, *cr = cb + 64;
        const jd_yuv_t *luma = jd->mcubuf + (y >> 3) * blocks_x * 64 + (y & 7) * 8;
        if (width == 16) // the usual case: two pixels share one colour
        {
            uint16_t *pixel = out;
            for (int half = 0; half < 2; half++, luma += 64)
            {
                for (int x = 0; x < 8; x += 2, pixel += 2)
                {
                    const int b = *cb++ - 128, r = *cr++ - 128;
                    const int add_r = (1436 * r) >> 10, add_g = -((352 * b + 731 * r) >> 10), add_b = (1815 * b) >> 10;
                    const int y0 = luma[x], y1 = luma[x + 1];
                    pixel[0] = red[(y0 + add_r) & 1023] | green[(y0 + add_g) & 1023] | blue[(y0 + add_b) & 1023];
                    pixel[1] = red[(y1 + add_r) & 1023] | green[(y1 + add_g) & 1023] | blue[(y1 + add_b) & 1023];
                }
            }
            continue;
        }
        for (int x = 0; x < width; x++)
        {
            const int b = cb[x >> shift_x] - 128, r = cr[x >> shift_x] - 128, l = luma[(x >> 3) * 64 + (x & 7)];
            out[x] = red[(l + ((1436 * r) >> 10)) & 1023] | green[(l - ((352 * b + 731 * r) >> 10)) & 1023]
                     | blue[(l + ((1815 * b) >> 10)) & 1023];
        }
    }
}

bool jpegframe_decode(const uint8_t *data, size_t size, void *work, uint16_t *pixels, int stride, int max_width, int max_height)
{
    source_t source = {data, size};
    JDEC jd;

    if (jd_prepare(&jd, &read_source, work, JPEGFRAME_WORK_SIZE, &source) != JDR_OK || jd.width > max_width || jd.height > max_height)
        return false;

    const int mx = jd.msx * 8, my = jd.msy * 8;
    unsigned restart = 0, restarts = 0;
    for (int y = 0; y < jd.height; y += my)
    {
        for (int x = 0; x < jd.width; x += mx)
        {
            if (jd.nrst && restart++ == jd.nrst)
            {
                if (jd_restart(&jd, restarts++) != JDR_OK)
                    return false;
                restart = 1;
            }
            if (jd_mcu_load(&jd) != JDR_OK)
                return false;
            draw_mcu(&jd, pixels + y * stride + x, stride, jd.width - x < mx ? jd.width - x : mx, jd.height - y < my ? jd.height - y : my);
        }
    }
    return true;
}
