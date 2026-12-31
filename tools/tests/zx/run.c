// Runs the kit's ZX Spectrum on a PC and writes pictures (PPM) and sound (WAV): see build.sh.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
//   run ROMFOLDER [-128] [-o PREFIX] [-f FRAMES] [-p EVERY] [-k "FRAME:KEYS ..."] [-j "FRAME:BITS ..."] [FILE]
//
// ROMFOLDER holds 48.rom, 128-0.rom and 128-1.rom. Keys are held for 5 frames: letters, digits, E = Enter as "^",
// Symbol Shift as "$" and Caps Shift as "%" together with the next one.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zx.h"

static uint8_t *slurp(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    rewind(f);
    uint8_t *data = malloc(*size + 1);
    *size = fread(data, 1, *size, f);
    fclose(f);
    return data;
}

static void rom(const char *folder, const char *name, int model, int which)
{
    char path[1000];
    size_t size;
    snprintf(path, sizeof(path), "%s/%s", folder, name);
    uint8_t *data = slurp(path, &size);
    if (data && size == ZX_ROM_SIZE)
        zx_set_rom(model, which, data);
    free(data);
}

static void picture(const char *prefix, int n, const uint8_t *pixels)
{
    char path[1000];
    snprintf(path, sizeof(path), "%s%05d.ppm", prefix, n);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6 %d %d 255\n", ZX_WIDTH, ZX_HEIGHT);
    for (int i = 0; i < ZX_WIDTH * ZX_HEIGHT; i++)
        fwrite(zx_colours[pixels[i]], 3, 1, f);
    fclose(f);
}

int main(int argc, char **argv)
{
    static uint8_t pixels[ZX_WIDTH * ZX_HEIGHT] __attribute__((aligned(4)));
    const char *prefix = NULL, *file = NULL, *keys = "", *pads = "";
    int model = ZX_48K, frames = 500, every = 0, playing = 0, last = 0;
    if (argc < 2)
        return 2;
    for (int i = 2; i < argc; i++)
    {
        if (!strcmp(argv[i], "-128")) model = ZX_128K;
        else if (!strcmp(argv[i], "-o")) prefix = argv[++i];
        else if (!strcmp(argv[i], "-f")) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-p")) every = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-k")) keys = argv[++i];
        else if (!strcmp(argv[i], "-j")) pads = argv[++i];
        else file = argv[i];
    }
    if (!zx_init(32000))
        return 1;
    rom(argv[1], "48.rom", ZX_48K, 0), rom(argv[1], "128-0.rom", ZX_128K, 0), rom(argv[1], "128-1.rom", ZX_128K, 1);
    zx_reset(model);
    if (file)
    {
        size_t size;
        uint8_t *data = slurp(file, &size);
        const char *ext = strrchr(file, '.');
        zx_file_t type = data ? zx_file_type(data, size, ext ? ext + 1 : "") : ZX_FILE_UNKNOWN;
        if (type == ZX_FILE_TAP || type == ZX_FILE_TZX)
        {
            if (!zx_tape_insert(type, data, size))
                return printf("bad tape\n"), 1;
            zx_autoload();
        }
        else if (!zx_snapshot_load(type, data, size))
            return printf("bad snapshot\n"), 1;
        else
            free(data);
    }
    FILE *wav = NULL;
    if (prefix)
    {
        char path[1000];
        snprintf(path, sizeof(path), "%s.wav", prefix);
        wav = fopen(path, "wb");
        for (int i = 0; i < 44; i++) fputc(0, wav);
    }
    uint64_t hash = 0xcbf29ce484222325u;
    int samples = 0, peak = 0;
    for (int n = 0; n < frames; n++)
    {
        if (!zx_autoload_busy())
            zx_keys_release();
        zx_joystick(0);
        for (const char *p = keys; *p;)
        {
            int at = strtol(p, (char **)&p, 10);
            for (p += *p == ':'; *p && *p != ' '; p++)
            {
                bool on = n >= at && n < at + 5;
                int key = *p == '^' ? ZX_KEY_ENTER : *p == '$' ? ZX_KEY_SYMBOL : *p == '%' ? ZX_KEY_SHIFT : *p == '_' ? ZX_KEY_SPACE : zx_key_of(*p);
                if (on) zx_key(key, true);
                if (*p != '$' && *p != '%') at += 10;
            }
            while (*p == ' ') p++;
        }
        for (const char *p = pads; *p;) // From this frame on, for 25 frames
        {
            int at = strtol(p, (char **)&p, 10), bits = strtol(p + 1, (char **)&p, 10);
            if (n >= at && n < at + 25) zx_joystick(bits);
            while (*p == ' ') p++;
        }
        zx_run_frame(pixels);
        if (zx_tape_playing() != playing)
            printf("frame %d: tape %s\n", n, (playing = !playing) ? "plays" : "stops");
        const char *problem = zx_tape_problem();
        if (problem) printf("frame %d: tape block %s is not supported\n", n, problem);
        int16_t out[2000];
        int count = zx_audio(out, 2000);
        samples += count;
        for (int i = 0; i < count; i++)
            if (abs(out[i]) > peak) peak = abs(out[i]);
        if (wav) fwrite(out, 2, count, wav);
        for (size_t i = 0; i < sizeof(pixels); i++)
            hash = (hash ^ pixels[i]) * 0x100000001b3u;
        if (prefix && ((every && n % every == every - 1) || n == frames - 1))
            picture(prefix, n, pixels), last = n;
    }
    (void)last;
    printf("%d frames, %d samples, peak %d, picture hash %016llx\n", frames, samples, peak, (unsigned long long)hash);
    if (wav)
    {
        uint32_t h[11] = {0x46464952, 36 + samples * 2, 0x45564157, 0x20746D66, 16, 1 | 1 << 16, 32000, 64000, 2 | 16 << 16, 0x61746164, samples * 2};
        rewind(wav), fwrite(h, 4, 11, wav), fclose(wav);
    }
    zx_free();
    return 0;
}
