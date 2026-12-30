// Loads a picture file and makes it fit the screen. Each screen pixel becomes the average of the picture's pixels that fall
// on it. JPEG files are decoded block by block and PNG files line by line, so a large picture needs little more memory
// than a small one. The rows of screen pixels are finished from the top down, so only a few of them are open at a time.
#include <lodepng.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jpegframe.h"
#include "picture.h"
#include "tjpgd.h"

#ifdef ESP_PLATFORM
#include <esp_idf_version.h>
#endif
#if defined(ESP_PLATFORM) && ESP_IDF_VERSION_MAJOR < 5
#include <rom/miniz.h>
#else
#include <miniz.h>
#endif

typedef struct
{
    uint32_t a, b, c, count; // red, green, blue or Y, Cb, Cr
} cell_t;

#define OPEN_ROWS 20 // a row of JPEG blocks is 16 lines high, and these fall on 16 rows at the most

typedef struct
{
    cell_t *cells;     // OPEN_ROWS rows, used in turn
    int done;          // rows that are drawn
    uint16_t *pixels;  // where to
    int to_width, to_height;
    uint16_t *columns; // the cell for every x of the picture
    int width, height; // on the screen, before turning
    int source_width, source_height;
    int turn;          // EXIF orientation, 1 to 8
    bool ycc;
} fit_t;

static const char *NO_MEMORY = "Not enough memory";
static const char *DAMAGED = "The file is damaged";

static const char *fit_open(fit_t *fit, int source_width, int source_height)
{
    int width = fit->to_width, height = fit->to_height;
    if (source_width < 1 || source_height < 1 || source_width > 65535 || source_height > 65535)
        return DAMAGED;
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

    fit->cells = calloc(fit->width * OPEN_ROWS, sizeof(cell_t));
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

static inline int clip(int value)
{
    return value < 0 ? 0 : value > 255 ? 255 : value;
}

// Draws the next row and makes its place free for another
static void fit_draw_row(fit_t *fit)
{
    const int W = fit->width - 1, H = fit->height - 1, y = fit->done++;
    const int left = (fit->to_width - (fit->turn >= 5 ? fit->height : fit->width)) / 2;
    const int top = (fit->to_height - (fit->turn >= 5 ? fit->width : fit->height)) / 2;
    cell_t *cell = fit->cells + y % OPEN_ROWS * fit->width;

    for (int x = 0; x <= W; x++, cell++)
    {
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
        fit->pixels[(top + to_y) * fit->to_width + left + to_x] = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
        *cell = (cell_t){0};
    }
}

// The cells for line y of the picture. The lines come in order, or at least by rows of JPEG blocks.
static inline cell_t *fit_row(fit_t *fit, int y)
{
    const int row = (int64_t)y * fit->height / fit->source_height;
    while (row >= fit->done + OPEN_ROWS)
        fit_draw_row(fit);
    return fit->cells + row % OPEN_ROWS * fit->width;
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

static const char *load_jpeg(FILE *fp, fit_t *fit)
{
    JDEC jd;
    void *work = malloc(JPEGFRAME_WORK_SIZE);
    if (!work)
        return NO_MEMORY;

    fit->turn = read_orientation(fp);
    fit->ycc = true;
    fseek(fp, 0, SEEK_SET);
    const JRESULT result = jd_prepare(&jd, read_source, work, JPEGFRAME_WORK_SIZE, fp);
    const char *reason = result == JDR_OK ? fit_open(fit, jd.width, jd.height)
                         : result == JDR_FMT3 ? "This kind of JPEG can't be shown.\nSave it as a baseline JPEG."
                                              : DAMAGED;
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
    bool any = false;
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
            any = true;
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
    return any ? NULL : DAMAGED; // nothing at all
}

static inline void fit_add_row(fit_t *fit, int y, const uint8_t *rgba)
{
    cell_t *row = fit_row(fit, y);
    for (int x = 0; x < fit->source_width; x++, rgba += 4)
    {
        const int solid = rgba[3], back = (255 - solid) * 192; // see-through parts go to light grey: most drawings are dark
        fit_add(&row[fit->columns[x]], (rgba[0] * solid + back) / 255, (rgba[1] * solid + back) / 255, (rgba[2] * solid + back) / 255);
    }
}

// An interlaced file comes as seven pictures, one after the other: LodePNG sorts them out, in memory
static const char *load_png_whole(FILE *fp, fit_t *fit)
{
    uint8_t *data = NULL, *image = NULL;
    unsigned w = 0, h = 0, error = 83;

    if ((int64_t)fit->source_width * fit->source_height > 1000000) // 4 MB, and LodePNG needs it twice
        return "The picture is too large.\nInterlaced PNG: up to 1 million pixels.";
    fseek(fp, 0, SEEK_END);
    const long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (size > 0 && (data = malloc(size)))
        error = fread(data, 1, size, fp) == (size_t)size ? lodepng_decode32(&image, &w, &h, data, size) : 1;
    free(data);
    if (!error)
    {
        for (unsigned y = 0; y < h; y++)
            fit_add_row(fit, y, image + (size_t)y * w * 4);
    }
    free(image);
    return error == 83 ? NO_MEMORY : error ? DAMAGED : NULL;
}

// PNG specification, filter method 0. left: bytes to the same part of the pixel before.
static bool unfilter(int type, uint8_t *line, const uint8_t *above, size_t length, size_t left)
{
    switch (type)
    {
        case 0:
            return true;
        case 1:
            for (size_t i = left; i < length; i++)
                line[i] += line[i - left];
            return true;
        case 2:
            for (size_t i = 0; i < length; i++)
                line[i] += above[i];
            return true;
        case 3:
            for (size_t i = 0; i < length; i++)
                line[i] += ((i < left ? 0 : line[i - left]) + above[i]) >> 1;
            return true;
        case 4:
            for (size_t i = 0; i < length; i++)
            {
                const int a = i < left ? 0 : line[i - left], b = above[i], c = i < left ? 0 : above[i - left];
                const int pa = abs(b - c), pb = abs(a - c), pc = abs(a + b - 2 * c);
                line[i] += pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
            }
            return true;
    }
    return false;
}

// Unpacks and shrinks the picture line by line, so that its height doesn't matter for the memory
static const char *load_png(FILE *fp, fit_t *fit)
{
    enum { INPUT = 8192, CHUNK = 12 + 256 * 3 }; // CHUNK: the largest palette with its head and checksum
    const char *reason = DAMAGED;
    uint8_t *input = malloc(INPUT), *dict = malloc(TINFL_LZ_DICT_SIZE), *lines = NULL, *rgba = NULL;
    tinfl_decompressor *inflator = malloc(sizeof(tinfl_decompressor));
    const LodePNGColorMode to = {.colortype = LCT_RGBA, .bitdepth = 8};
    LodePNGState state;
    unsigned w = 0, h = 0;
    uint32_t left_in_chunk = 0;

    lodepng_state_init(&state);
    if (!input || !dict || !inflator)
    {
        reason = NO_MEMORY;
        goto done;
    }
    fseek(fp, 0, SEEK_SET);
    if (fread(input, 1, 33, fp) != 33 || lodepng_inspect(&w, &h, &state, input, 33) != 0)
        goto done;
    if ((reason = fit_open(fit, w, h)))
        goto done;
    if (state.info_png.interlace_method)
    {
        reason = load_png_whole(fp, fit);
        goto done;
    }

    // The colours come before the picture
    reason = DAMAGED;
    LodePNGColorMode *from = &state.info_png.color;
    while (true)
    {
        if (fread(input, 1, 8, fp) != 8)
            goto done;
        left_in_chunk = lodepng_chunk_length(input);
        if (lodepng_chunk_type_equals(input, "IDAT"))
            break;
        if (left_in_chunk > INT32_MAX - 4 || lodepng_chunk_type_equals(input, "IEND"))
            goto done;
        if (lodepng_chunk_type_equals(input, "PLTE") || lodepng_chunk_type_equals(input, "tRNS"))
        {
            if (left_in_chunk + 12 > CHUNK || fread(input + 8, 1, left_in_chunk + 4, fp) != left_in_chunk + 4 ||
                lodepng_inspect_chunk(&state, 0, input, left_in_chunk + 12) != 0)
                goto done;
        }
        else if (fseek(fp, left_in_chunk + 4, SEEK_CUR) != 0)
            goto done;
    }
    if (from->colortype == LCT_PALETTE && !from->palettesize)
        goto done;

    const size_t bpp = lodepng_get_bpp(from), length = (w * bpp + 7) / 8;
    lines = calloc(2, length + 1); // each with its filter type in front
    rgba = malloc(w * 4);
    if (!lines || !rgba)
    {
        reason = NO_MEMORY;
        goto done;
    }

    // From here on, show what there is: DAMAGED stays only when that is nothing
    uint8_t *line = lines, *above = lines + length + 1;
    size_t in_pos = 0, in_size = 0, dict_pos = 0, filled = 0;
    unsigned y = 0;
    bool more = true;
    tinfl_status status = TINFL_STATUS_NEEDS_MORE_INPUT;
    tinfl_init(inflator);
    while (y < h)
    {
        if (in_pos == in_size && more)
        {
            while (left_in_chunk == 0 && more) // the next part, after this one's checksum
            {
                uint8_t head[12];
                more = fread(head, 1, 12, fp) == 12 && lodepng_chunk_type_equals(head + 4, "IDAT");
                left_in_chunk = more ? lodepng_chunk_length(head + 4) : 0;
            }
            in_pos = 0;
            in_size = more ? fread(input, 1, left_in_chunk < INPUT ? left_in_chunk : INPUT, fp) : 0;
            left_in_chunk -= in_size;
            more = in_size > 0;
        }
        size_t taken = in_size - in_pos, made = TINFL_LZ_DICT_SIZE - dict_pos;
        status = tinfl_decompress(inflator, input + in_pos, &taken, dict, dict + dict_pos, &made,
                                  TINFL_FLAG_PARSE_ZLIB_HEADER | (more ? TINFL_FLAG_HAS_MORE_INPUT : 0));
        in_pos += taken;
        for (size_t pos = dict_pos, end = dict_pos + made; pos < end && y < h;)
        {
            const size_t part = end - pos < length + 1 - filled ? end - pos : length + 1 - filled;
            memcpy(line + filled, dict + pos, part);
            pos += part;
            filled += part;
            if (filled <= length)
                break;
            if (!unfilter(line[0], line + 1, above + 1, length, bpp < 8 ? 1 : bpp / 8) ||
                lodepng_convert(rgba, line + 1, &to, from, w, 1) != 0)
                goto done;
            fit_add_row(fit, y++, rgba);
            reason = NULL;
            uint8_t *temp = line;
            line = above;
            above = temp;
            filled = 0;
        }
        dict_pos = (dict_pos + made) & (TINFL_LZ_DICT_SIZE - 1);
        if (status <= TINFL_STATUS_DONE || (status == TINFL_STATUS_NEEDS_MORE_INPUT && !more))
            break;
    }
done:
    lodepng_state_cleanup(&state);
    free(inflator);
    free(input);
    free(dict);
    free(lines);
    free(rgba);
    return reason;
}

const char *picture_load(const char *path, uint16_t *pixels, int width, int height, int *shown_width, int *shown_height)
{
    uint8_t magic[4] = {0};
    fit_t fit = {.turn = 1, .pixels = pixels, .to_width = width, .to_height = height};
    const char *reason = "This is not a JPEG or PNG file";

    memset(pixels, 0, width * height * sizeof(uint16_t));
    FILE *fp = fopen(path, "rb");
    if (!fp)
        return "The file can't be read";
    setvbuf(fp, NULL, _IOFBF, 8192);
    if (fread(magic, 1, 4, fp) == 4)
    {
        if (magic[0] == 0xFF && magic[1] == 0xD8)
            reason = load_jpeg(fp, &fit);
        else if (memcmp(magic, "\x89PNG", 4) == 0)
            reason = load_png(fp, &fit);
    }
    fclose(fp);
    while (!reason && fit.done < fit.height)
        fit_draw_row(&fit);
    *shown_width = fit.turn >= 5 ? fit.height : fit.width;
    *shown_height = fit.turn >= 5 ? fit.width : fit.height;
    free(fit.cells);
    free(fit.columns);
    return reason;
}

void picture_window(const uint16_t *from, int from_width, int from_height, int total_width, int total_height,
                    uint16_t *out, int width, int height, int *x, int *y)
{
    const int room_x = total_width - width, room_y = total_height - height;
    *x = *x > room_x ? room_x : *x;
    *y = *y > room_y ? room_y : *y;
    *x = room_x < 0 ? room_x / 2 : *x < 0 ? 0 : *x; // a side smaller than the screen stays in the middle
    *y = room_y < 0 ? room_y / 2 : *y < 0 ? 0 : *y;
    from += (height * 2 - from_height) / 2 * width * 2 + (width * 2 - from_width) / 2;

    for (int row = 0; row < height; row++, out += width)
    {
        const int at_y = *y + row;
        if (at_y < 0 || at_y >= total_height)
        {
            memset(out, 0, width * sizeof(uint16_t));
            continue;
        }
        const uint16_t *line = from + at_y * from_height / total_height * width * 2;
        for (int column = 0; column < width; column++)
        {
            const int at_x = *x + column;
            out[column] = at_x < 0 || at_x >= total_width ? 0 : line[at_x * from_width / total_width];
        }
    }
}
