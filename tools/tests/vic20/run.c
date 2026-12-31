// Runs the kit's VIC-20 on a PC and writes pictures (PPM) and sound (WAV): see build.sh.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
//   run ROMFOLDER [-ntsc] [-m RAM] [-o PREFIX] [-f FRAMES] [-p EVERY] [-k "FRAME:KEYS ..."] [-j "FRAME:BITS ..."] [FILE ...]
//
// ROMFOLDER holds basic.rom, kernal.rom and chars.rom. RAM: 1 = 3 KB, 2 = 8 KB, 6 = 16 KB, 14 = 24 KB, 15 = all.
// Keys are held for 5 frames: letters, digits, "^" = RETURN, "|" = F1, "&" = F7, "%" = SHIFT together with the next one.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vic20.h"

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

static void picture(const char *prefix, int n, const uint8_t *pixels, int height)
{
    char path[1000];
    snprintf(path, sizeof(path), "%s%05d.ppm", prefix, n);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6 %d %d 255\n", VIC_WIDTH, height);
    for (int i = 0; i < VIC_WIDTH * height; i++)
        fwrite(vic_colours[pixels[i]], 3, 1, f);
    fclose(f);
}

int main(int argc, char **argv)
{
    static uint8_t pixels[VIC_WIDTH * VIC_TALL] __attribute__((aligned(4)));
    static const char *names[] = {"basic.rom", "kernal.rom", "chars.rom"};
    const char *prefix = NULL, *files[8] = {0}, *keys = "", *pads = "";
    int standard = -1, ram = -1, frames = 500, every = 0, count = 0;
    if (argc < 2)
        return 2;
    for (int i = 2; i < argc; i++)
    {
        if (!strcmp(argv[i], "-ntsc")) standard = VIC_NTSC;
        else if (!strcmp(argv[i], "-m")) ram = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-o")) prefix = argv[++i];
        else if (!strcmp(argv[i], "-f")) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-p")) every = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-k")) keys = argv[++i];
        else if (!strcmp(argv[i], "-j")) pads = argv[++i];
        else if (count < 8) files[count++] = argv[i];
    }
    if (!vic_init(32000))
        return 1;
    for (int i = 0; i < 3; i++)
    {
        char path[1000];
        size_t size = 0;
        snprintf(path, sizeof(path), "%s/%s", argv[1], names[i]);
        uint8_t *data = slurp(path, &size);
        if (!data || !vic_set_rom(i, data, size))
            return printf("%s: not there or of the wrong size\n", path), 1;
        free(data);
    }
    for (int i = 0; i < count || i == 0; i++)
    {
        size_t size = 0;
        uint8_t *data = files[i] ? slurp(files[i], &size) : NULL;
        const char *ext = files[i] ? strrchr(files[i], '.') : NULL;
        ext = ext ? ext + 1 : "";
        vic_file_t type = data ? vic_file_type(data, size, ext) : VIC_FILE_UNKNOWN;
        if (i == 0)
        {
            if (ram < 0)
                ram = data ? vic_file_ram(type, data, size) : 0;
            vic_reset(standard < 0 ? vic_rom_standard() : standard, ram < 0 ? 0 : ram);
        }
        bool ok = !files[i];
        if (type == VIC_FILE_CART) ok = vic_insert_cart(data, size, ext), free(data);
        else if (type == VIC_FILE_PRG || type == VIC_FILE_T64) ok = vic_start_program(type, data, size), free(data);
        else if (type == VIC_FILE_D64) ok = vic_insert_disk(data, size) && vic_start_disk();
        else if (type == VIC_FILE_TAP) { ok = vic_insert_tape(data, size); if (ok) vic_start_tape(); }
        if (!ok)
            return printf("%s: not a file for this machine\n", files[i]), 1;
    }
    FILE *wav = NULL;
    if (prefix)
    {
        char path[1000];
        snprintf(path, sizeof(path), "%s.wav", prefix);
        wav = fopen(path, "wb");
        for (int i = 0; i < 44; i++) fputc(0, wav);
    }
    int playing = 0;
    uint64_t hash = 0xcbf29ce484222325u;
    int samples = 0, peak = 0;
    for (int n = 0; n < frames; n++)
    {
        vic_keys_release();
        vic_joystick(0);
        for (const char *p = keys; *p;)
        {
            int at = strtol(p, (char **)&p, 10);
            for (p += *p == ':'; *p && *p != ' '; p++)
            {
                bool on = n >= at && n < at + 5;
                int key = *p == '^' ? VIC_KEY_RETURN : *p == '|' ? VIC_KEY_F1 : *p == '&' ? VIC_KEY_F7 : *p == '%' ? VIC_KEY_SHIFT : *p == '_' ? VIC_KEY_SPACE : vic_key_of(*p);
                if (on) vic_key(key, true);
                if (*p != '%') at += 10;
            }
            while (*p == ' ') p++;
        }
        for (const char *p = pads; *p;) // From this frame on, for 25 frames
        {
            int at = strtol(p, (char **)&p, 10), bits = strtol(p + 1, (char **)&p, 10);
            if (n >= at && n < at + 25) vic_joystick(bits);
            while (*p == ' ') p++;
        }
        int height = vic_height();
        vic_run_frame(pixels);
        if (vic_tape_running() != playing)
            printf("frame %d: tape %s\n", n, (playing = !playing) ? "plays" : "stops");
        int16_t out[2000];
        int count = vic_audio(out, 2000);
        samples += count;
        for (int i = 0; i < count; i++)
            if (abs(out[i]) > peak) peak = abs(out[i]);
        if (wav) fwrite(out, 2, count, wav);
        for (size_t i = 0; i < sizeof(pixels); i++)
            hash = (hash ^ pixels[i]) * 0x100000001b3u;
        if (prefix && ((every && n % every == every - 1) || n == frames - 1))
            picture(prefix, n, pixels, height);
    }
    printf("%d frames, %d samples, peak %d, picture hash %016llx\n", frames, samples, peak, (unsigned long long)hash);
    if (wav)
    {
        uint32_t h[11] = {0x46464952, 36 + samples * 2, 0x45564157, 0x20746D66, 16, 1 | 1 << 16, 32000, 64000, 2 | 16 << 16, 0x61746164, samples * 2};
        rewind(wav), fwrite(h, 4, 11, wav), fclose(wav);
    }
    vic_free();
    return 0;
}
