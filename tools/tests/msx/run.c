// Runs the kit's MSX on a PC, without a window: tools/tests/msx/build.sh, then see usage().
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"

static void usage(void)
{
    puts("run [-bios main.rom] [-logo logo.rom] [-sub sub.rom] [-disk disk.rom] [-dsk image.dsk] [-mapper n] [-frames n]\n"
         "    [-keys 'frame:what[*length],...'] [-shot frame,frame,... -out name] [-wav file] [-state frame] [-hash] [game.rom]\n"
         "what: up down left right a b (joystick), or a key: space return esc f1-f5 0-9 A-Z cup cdown cleft cright");
    exit(2);
}

static uint8_t *load(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        perror(path), exit(1);
    fseek(f, 0, SEEK_END), *size = ftell(f), rewind(f);
    uint8_t *p = malloc(*size + 1);
    if (fread(p, 1, *size, f) != *size)
        exit(1);
    fclose(f);
    return p;
}

static bool disk_io(void *file, uint32_t sector, uint8_t *data, bool write)
{
    if (fseek(file, sector * 512L, SEEK_SET))
        return false;
    return (write ? fwrite(data, 512, 1, file) : fread(data, 512, 1, file)) == 1;
}

static void press(const char *what, bool down)
{
    static int pad;
    static const char *const pads[6] = {"up", "down", "left", "right", "a", "b"};
    static const struct { const char *name; int key; } keys[] = {
        {"space", MSX_KEY_SPACE}, {"return", MSX_KEY_RETURN}, {"esc", MSX_KEY_ESC}, {"f1", MSX_KEY_F1}, {"f2", MSX_KEY_F2},
        {"f3", MSX_KEY_F3}, {"f4", MSX_KEY_F4}, {"f5", MSX_KEY_F5}, {"cup", MSX_KEY_UP}, {"cdown", MSX_KEY_DOWN},
        {"cleft", MSX_KEY_LEFT}, {"cright", MSX_KEY_RIGHT}, {"period", MSX_KEY_PERIOD}, {"quote", MSX_KEY_QUOTE},
        {"shift", MSX_KEY_SHIFT}, {"ctrl", MSX_KEY_CTRL}};
    for (int i = 0; i < 6; i++)
        if (!strcmp(what, pads[i]))
        {
            pad = down ? pad | (1 << i) : pad & ~(1 << i);
            msx_pad(0, pad);
            return;
        }
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); i++)
        if (!strcmp(what, keys[i].name))
        {
            msx_key(keys[i].key, down);
            return;
        }
    if (what[0] >= '0' && what[0] <= '7') msx_key(what[0] - '0', down);
    else if (what[0] == '8' || what[0] == '9') msx_key(MSX_KEY_8 + what[0] - '8', down);
    else if (what[0] >= 'A' && what[0] <= 'Z') msx_key(MSX_KEY_LETTER(what[0]), down);
    else usage();
}

static struct { int from, to; char what[12]; } script[256];
static uint16_t pixels[MSX_WIDTH * MSX_HEIGHT];

int main(int argc, char **argv)
{
    const char *bios = NULL, *logo = NULL, *sub = NULL, *disk = NULL, *dsk = NULL, *out = "shot", *wav = NULL, *game = NULL;
    char *shots = NULL;
    int frames = 600, mapper = 0, steps = 0, state = -1, hash = 0, trace = 0;
    size_t size;
    for (int i = 1; i < argc; i++)
    {
        #define ARG(n) (!strcmp(argv[i], n) && i + 1 < argc)
        if (ARG("-bios")) bios = argv[++i];
        else if (ARG("-logo")) logo = argv[++i];
        else if (ARG("-sub")) sub = argv[++i];
        else if (ARG("-disk")) disk = argv[++i];
        else if (ARG("-dsk")) dsk = argv[++i];
        else if (ARG("-mapper")) mapper = atoi(argv[++i]);
        else if (ARG("-frames")) frames = atoi(argv[++i]);
        else if (ARG("-shot")) shots = argv[++i];
        else if (ARG("-out")) out = argv[++i];
        else if (ARG("-wav")) wav = argv[++i];
        else if (ARG("-state")) state = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-hash")) hash = 1;
        else if (!strcmp(argv[i], "-pc")) trace = 1;
        else if (ARG("-keys"))
            for (char *t = strtok(argv[++i], ","); t && steps < 256; t = strtok(NULL, ","), steps++)
            {
                int length = 5;
                if (sscanf(t, "%d:%11[^*]*%d", &script[steps].from, script[steps].what, &length) < 2)
                    usage();
                script[steps].to = script[steps].from + length;
            }
        else if (argv[i][0] == '-') usage();
        else game = argv[i];
    }
    if (!bios || !msx_init(32000))
        usage();
    uint8_t *main_rom = calloc(1, 0xC000), *part = load(bios, &size);
    memcpy(main_rom, part, size < 0xC000 ? size : 0xC000);
    size_t main_size = size;
    if (logo)
        part = load(logo, &size), memcpy(main_rom + 0x8000, part, 0x4000), main_size = 0xC000;
    msx_set_bios(MSX_BIOS_MAIN, main_rom, main_size);
    if (sub)
        part = load(sub, &size), msx_set_bios(MSX_BIOS_SUB, part, size);
    if (disk)
        part = load(disk, &size), msx_set_bios(MSX_BIOS_DISK, part, size);
    if (dsk)
    {
        FILE *f = fopen(dsk, "r+b");
        if (!f)
            perror(dsk), exit(1);
        fseek(f, 0, SEEK_END);
        msx_set_disk(f, ftell(f) / 512, disk_io);
    }
    if (game)
    {
        part = load(game, &size);
        msx_set_cart(part, size, mapper);
        if (!hash)
            printf("%s: %zu bytes, %s\n", game, size, msx_mapper_names[msx_cart_mapper()]);
    }
    msx_reset();

    FILE *w = wav ? fopen(wav, "wb") : NULL;
    uint32_t samples = 0, sum = 2166136261u;
    if (w)
        fseek(w, 44, SEEK_SET);
    for (int f = 0; f < frames; f++)
    {
        for (int i = 0; i < steps; i++)
            if (f == script[i].from || f == script[i].to)
                press(script[i].what, f == script[i].from);
        if (f == state) // Save, spoil everything, load: the rest must be as if nothing had happened
        {
            uint8_t *s = malloc(msx_state_size());
            msx_state_save(s);
            for (int i = 0; i < 50; i++)
                msx_run_frame(pixels), msx_audio((int16_t[2000]){0}, 2000);
            if (!msx_state_load(s, msx_state_size()))
                puts("state refused"), exit(1);
            free(s);
        }
        msx_run_frame(pixels);
        if (trace && f >= frames - 12)
            printf("frame %d: PC %04X SP %04X slots %02X\n", f, msx.cpu.r.pc.w, msx.cpu.r.sp.w, msx.c.slots);
        int16_t sound[2000];
        int n = msx_audio(sound, 2000);
        samples += n;
        if (w)
            fwrite(sound, 2, n, w);
        if (hash)
            for (int i = 0; i < MSX_WIDTH * MSX_HEIGHT; i++)
                sum = (sum ^ pixels[i]) * 16777619u;
        char number[16], *at;
        snprintf(number, sizeof(number), "%d", f);
        if (shots && (at = strstr(shots, number)) && (at == shots || at[-1] == ',') && strchr(",", at[strlen(number)]))
        {
            char name[600];
            snprintf(name, sizeof(name), "%s-%05d.ppm", out, f);
            FILE *p = fopen(name, "wb");
            fprintf(p, "P6 %d %d 255\n", MSX_WIDTH, MSX_HEIGHT);
            for (int i = 0; i < MSX_WIDTH * MSX_HEIGHT; i++)
            {
                uint16_t c = (pixels[i] << 8) | (pixels[i] >> 8);
                fputc((c >> 11) * 255 / 31, p), fputc(((c >> 5) & 63) * 255 / 63, p), fputc((c & 31) * 255 / 31, p);
            }
            fclose(p);
        }
    }
    if (w)
    {
        uint32_t bytes = samples * 2, h[11] = {0x46464952, 36 + bytes, 0x45564157, 0x20746D66, 16, 0x00010001, 32000, 64000, 0x00100002, 0x61746164, bytes};
        rewind(w), fwrite(h, 44, 1, w), fclose(w);
    }
    if (hash)
        printf("%08x\n", sum);
    msx_free();
}
