// Runs one arcade set on the PC and saves what came out: last picture, sound, program memory.
//   run_board list                       the games, with every ROM file and where it goes
//   run_board SET ROMDIR OUT FRAMES [state] [dip0 dip1 dip2]
// Button b (bit b of the ARC_ list) is held during frames 8b to 8b+7. "state" saves, runs on, and loads half-way:
// the result has to be the same. Licence: GPL-2.0.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "arcade.h"

#define RATE 48000
static const char *romdir;

void *arc_alloc(size_t size, bool fast) { return calloc(1, size); }

static bool loader(const char *set, const char *name, uint32_t crc, void *out, size_t size)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", romdir, name);
    FILE *f = fopen(path, "rb");
    bool ok = f && fread(out, 1, size, f) == size;
    if (f)
        fclose(f);
    return ok;
}

static FILE *out_file(const char *prefix, const char *ext)
{
    char path[512];
    snprintf(path, sizeof(path), "%s.%s", prefix, ext);
    FILE *f = fopen(path, "wb");
    if (!f)
        perror(path), exit(2);
    return f;
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "list"))
    {
        for (const arc_game_t *const *g = arc_games(); *g; g++)
            for (const arc_rom_t *r = (*g)->roms; r->name; r++)
                printf("%s %s %08x %d %x %x %x\n", (*g)->set, r->name, r->crc, r->region, r->offset, r->size,
                       (*g)->region_size[r->region]);
        return 0;
    }
    if (argc < 5)
        return 2;
    const arc_game_t *game = arc_find(argv[1]);
    romdir = argv[2];
    int frames = atoi(argv[4]), arg = 5;
    bool state = argc > arg && !strcmp(argv[arg], "state") && arg++;
    const char *error = game ? arc_load(game, RATE, loader) : "unknown set";
    if (error)
        return fprintf(stderr, "%s\n", error), 1;
    for (int i = 0; arg < argc; i++, arg++)
        arc.dip[i] = strtol(argv[arg], NULL, 0);

    int w = game->board->width, h = game->board->height, n = RATE / game->board->fps;
    uint8_t *fb = calloc(w, h);
    int16_t *pcm = calloc(n, 2);
    FILE *snd = out_file(argv[3], "pcm");
    clock_t t = clock();
    for (int i = 0; i < frames; i++)
    {
        if (state && i == frames / 2)
        {
            uint8_t *s = malloc(arc_state_size());
            arc_state_save(s);
            for (int k = 0; k < 20; k++)
                game->board->frame(0x1FF), game->board->audio(pcm, n);
            if (!arc_state_load(s, arc_state_size()))
                return fprintf(stderr, "state refused\n"), 1;
            free(s);
        }
        game->board->frame(1u << (i / 8) & 0x1FF);
        game->board->render(fb, w);
        game->board->audio(pcm, n);
        fwrite(pcm, 2, n, snd);
    }
    fprintf(stderr, "%s: %.0f us per frame\n", game->set, 1e6 * (clock() - t) / CLOCKS_PER_SEC / frames);
    fclose(snd);
    FILE *f = out_file(argv[3], "rgb");
    for (int i = 0; i < w * h; i++)
        for (int s = 16; s >= 0; s -= 8)
            fputc(arc.palette[fb[i]] >> s, f);
    fclose(f);
    f = out_file(argv[3], "cpu");
    fwrite(arc.rom[0], 1, game->region_size[0], f);
    fclose(f);
}
