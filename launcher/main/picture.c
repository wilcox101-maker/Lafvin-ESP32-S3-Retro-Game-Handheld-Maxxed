// Loads a picture file and makes it fit the screen. Each screen pixel becomes the average of the picture's pixels that fall
// on it. JPEG files are decoded block by block, so a large photo needs no more memory than a small one.
#include <lodepng.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "picture.h"
#include "tjpgd.h"

typedef struct
{
    uint32_t a, b, c, count; // red, green, blue or Y, Cb, Cr
} cell_t;

typedef struct
{
    cell_t *cells;     // width x height
    uint16_t *columns; // the cell for every x of the picture
    int width, height; // on the screen, before turning
    int source_width, source_height;
    int turn;          // EXIF orientation, 1 to 8
    bool ycc;
} fit_t;

#define WORK_SIZE (12 * 1024) // the JPEG decoder's working memory

static const char *NO_MEMORY = "Not enough memory";

static const char *fit_open(fit_t *fit, int source_width, int source_height, int width, int height)
{
    if (source_width < 1 || source_height < 1 || source_width > 65535 || source_height > 65535)
        return "The file is damaged";
    if (fit->turn >= 5) // these swap width and height
    {
        const int temp = width;
        width = height;
        height = temp;
    }
    fit->source_width = source_width;
    fit->source_height = source_height;
    fit->width = source_width;
    fit->height = source_height;
    if (fit->width > width)
    {
        fit->height = (int)((int64_t)source_height * width / source_width);
        fit->width = width;
    }
    if (fit->height > height)
    {
        fit->width = (int)((int64_t)source_width * height / source_height);
        fit->height = height;
    }
    fit->width = fit->width < 1 ? 1 : fit->width;
    fit->height = fit->height < 1 ? 1 : fit->height;

    fit->cells = calloc(fit->width * fit->height, sizeof(cell_t));
    fit->columns = malloc(source_width * sizeof(uint16_t));
    if (!fit->cells || !fit->columns)
        return NO_MEMORY;
    for (int x = 0; x < source_width; x++)
        fit->columns[x] = (int64_t)x * fit->width / source_width;
    return NULL;
}

static inline void fit_add(cell_t *cell, int a, int b, int c)
{
    cell->a += a;
    cell->b += b;
    cell->c += c;
    cell->count++;
}

static inline cell_t *fit_row(const fit_t *fit, int y)
{
    return fit->cells + (int64_t)y * fit->height / fit->source_height * fit->width;
}

static inline int clip(int value)
{
    return value < 0 ? 0 : value > 255 ? 255 : value;
}

static void fit_draw(const fit_t *fit, uint16_t *pixels, int width, int height)
{
    const int W = fit->width - 1, H = fit->height - 1;
    const int left = (width - (fit->turn >= 5 ? fit->height : fit->width)) / 2;
    const int top = (height - (fit->turn >= 5 ? fit->width : fit->height)) / 2;

    for (int y = 0; y <= H; y++)
    {
        for (int x = 0; x <= W; x++)
        {
            const cell_t *cell = &fit->cells[y * fit->width + x];
            if (!cell->count) // the file ended too early
                continue;
            int r = (cell->a + cell->count / 2) / cell->count;
            int g = (cell->b + cell->count / 2) / cell->count;
            int b = (cell->c + cell->count / 2) / cell->count;
            if (fit->ycc)
            {
                const int luma = r, cb = g - 128, cr = b - 128;
                r = clip(luma + (1436 * cr) / 1024);
                g = clip(luma - (352 * cb + 731 * cr) / 1024);
                b = clip(luma + (1815 * cb) / 1024);
            }
            int to_x = x, to_y = y;
            switch (fit->turn)
            {
                case 2: to_x = W - x; break;
                case 3: to_x = W - x, to_y = H - y; break;
                case 4: to_y = H - y; break;
                case 5: to_x = y, to_y = x; break;
                case 6: to_x = H - y, to_y = x; break;
                case 7: to_x = H - y, to_y = W - x; break;
                case 8: to_x = y, to_y = W - x; break;
            }
            pixels[(top + to_y) * width + left + to_x] = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
        }
    }
}

static size_t read_source(JDEC *jd, uint8_t *buffer, size_t length)
{
    FILE *fp = jd->device;
    if (buffer)
        return fread(buffer, 1, length, fp);
    return fseek(fp, length, SEEK_CUR) == 0 ? length : 0;
}

// Which way up the camera was held (EXIF 2.3, tag 0x0112 in the first directory)
static int read_orientation(FILE *fp)
{
    uint8_t d[1024];
    long pos = 2;
    while (fseek(fp, pos, SEEK_SET) == 0 && fread(d, 1, 4, fp) == 4 && d[0] == 0xFF && d[1] != 0xDA)
    {
        const int marker = d[1], size = d[2] << 8 | d[3];
        if (marker == 0xE1)
        {
            memset(d, 0, sizeof(d));
            const size_t want = size - 2 < (int)sizeof(d) ? size - 2 : (int)sizeof(d);
            if (size > 16 && fread(d, 1, want, fp) == want && memcmp(d, "Exif\0\0", 6) == 0)
            {
                const uint8_t *tiff = d + 6;
                const bool little = tiff[0] == 'I';
                #define U16(p) (little ? (p)[0] | (p)[1] << 8 : (p)[0] << 8 | (p)[1])
                const uint32_t offset = little ? tiff[4] | tiff[5] << 8 | tiff[6] << 16 | (uint32_t)tiff[7] << 24
                                               : (uint32_t)tiff[4] << 24 | tiff[5] << 16 | tiff[6] << 8 | tiff[7];
                if (offset > sizeof(d) - 6 - 2)
                    return 1;
                const int count = U16(tiff + offset);
                for (int i = 0; i < count && 6 + offset + 2 + i * 12 + 12 <= sizeof(d); i++)
                {
                    const uint8_t *entry = tiff + offset + 2 + i * 12;
                    const int value = U16(entry + 8);
                    if (U16(entry) == 0x0112)
                        return value >= 1 && value <= 8 ? value : 1;
                }
                return 1;
            }
        }
        pos += 2 + size;
    }
    return 1;
}

static const char *load_jpeg(FILE *fp, fit_t *fit, int width, int height)
{
    JDEC jd;
    void *work = malloc(WORK_SIZE);
    if (!work)
        return NO_MEMORY;

    fit->turn = read_orientation(fp);
    fit->ycc = true;
    fseek(fp, 0, SEEK_SET);
    const JRESULT result = jd_prepare(&jd, read_source, work, WORK_SIZE, fp);
    const char *reason = result == JDR_OK ? fit_open(fit, jd.width, jd.height, width, height)
                         : result == JDR_FMT3 ? "This kind of JPEG can't be shown.\nSave it as a baseline JPEG."
                                              : "The file is damaged";
    if (reason)
    {
        free(work);
        return reason;
    }

    // For large photos the average of each 8x8 block is enough. It is in the file as such, which saves most of the work.
    const bool coarse = jd.width >= fit->width * 8 && jd.height >= fit->height * 8;
    jd.scale = coarse ? 3 : 0;
    const int step = coarse ? 8 : 1, middle = coarse ? 4 : 0;
    const int mx = jd.msx * 8, my = jd.msy * 8;
    unsigned restart = 0, restarts = 0;
    for (int y = 0; y < jd.height; y += my)
    {
        for (int x = 0; x < jd.width; x += mx)
        {
            if (jd.nrst && restart++ == jd.nrst)
            {
                if (jd_restart(&jd, restarts++) != JDR_OK)
                    goto done; // damaged: show what there is
                restart = 1;
            }
            if (jd_mcu_load(&jd) != JDR_OK)
                goto done;
            const jd_yuv_t *luma = jd.mcubuf, *chroma = luma + jd.msx * jd.msy * 64;
            for (int iy = middle; iy < my && y + iy < jd.height; iy += step)
            {
                cell_t *row = fit_row(fit, y + iy);
                for (int ix = middle; ix < mx && x + ix < jd.width; ix += step)
                {
                    const jd_yuv_t *c = chroma + iy / jd.msy * 8 + ix / jd.msx;
                    const int l = luma[((iy >> 3) * jd.msx + (ix >> 3)) * 64 + (iy & 7) * 8 + (ix & 7)];
                    fit_add(&row[fit->columns[x + ix]], clip(l), clip(c[0]), clip(c[64]));
                }
            }
        }
    }
done:
    free(work);
    return NULL;
}

static const char *load_png(FILE *fp, fit_t *fit, int width, int height)
{
    uint8_t *data = NULL, *image = NULL;
    unsigned w = 0, h = 0;
    const char *reason = NO_MEMORY;
    LodePNGState state;

    fseek(fp, 0, SEEK_END);
    const long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    lodepng_state_init(&state);
    if (size <= 0 || !(data = malloc(size)))
        goto done;
    reason = "The file is damaged";
    if (fread(data, 1, size, fp) != (size_t)size || lodepng_inspect(&w, &h, &state, data, size) != 0)
        goto done;
    if ((uint64_t)w * h > 1000000) // unlike a JPEG it has to fit in memory whole, twice: 6 to 8 MB
    {
        reason = "The picture is too large.\nPNG: up to 1 million pixels.";
        goto done;
    }
    const bool alpha = lodepng_can_have_alpha(&state.info_png.color);
    const int bytes = alpha ? 4 : 3;
    const unsigned error = lodepng_decode_memory(&image, &w, &h, data, size, alpha ? LCT_RGBA : LCT_RGB, 8);
    if (error)
    {
        reason = error == 83 ? NO_MEMORY : reason;
        goto done;
    }
    free(data);
    data = NULL;
    if ((reason = fit_open(fit, w, h, width, height)))
        goto done;
    const uint8_t *p = image;
    for (unsigned y = 0; y < h; y++)
    {
        cell_t *row = fit_row(fit, y);
        for (unsigned x = 0; x < w; x++, p += bytes)
        {
            const int solid = alpha ? p[3] : 255; // see-through parts go to black
            fit_add(&row[fit->columns[x]], p[0] * solid / 255, p[1] * solid / 255, p[2] * solid / 255);
        }
    }
done:
    lodepng_state_cleanup(&state);
    free(image);
    free(data);
    return reason;
}

const char *picture_load(const char *path, uint16_t *pixels, int width, int height)
{
    uint8_t magic[4] = {0};
    fit_t fit = {.turn = 1};
    const char *reason = "This is not a JPEG or PNG file";

    memset(pixels, 0, width * height * sizeof(uint16_t));
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return "The file can't be read";
    setvbuf(fp, NULL, _IOFBF, 8192);
    if (fread(magic, 1, 4, fp) == 4)
    {
        if (magic[0] == 0xFF && magic[1] == 0xD8)
            reason = load_jpeg(fp, &fit, width, height);
        else if (memcmp(magic, "\x89PNG", 4) == 0)
            reason = load_png(fp, &fit, width, height);
    }
    fclose(fp);
    if (!reason)
        fit_draw(&fit, pixels, width, height);
    free(fit.cells);
    free(fit.columns);
    return reason;
}
