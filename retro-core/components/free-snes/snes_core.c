// The bridge between the app and the SNES core
#include "src/snes.h"
#include "src/idle_skip.h"
#include "src/spin_skip.h"
#include "src/picture.h"
#include "snes_core.h"

#define STATE_MAGIC 0x3153464C // "LFS1"
#define STATE_VERSION 1        // another number makes every older save useless, see src/saveload.h

void run_frame(Snes *);
bool snes_helpApu(Snes *);
extern void (*snes_apu_wake)(void);
uint16_t *g_ppu_vram;
bool g_new_ppu = true;
static Snes *snes;

const char *snes_core_start(uint8_t *rom, size_t size)
{
    // Files from copiers start with 512 bytes that are not the game
    if (size % 0x8000 == 512)
        rom += 512, size -= 512;
    if (size < 0x8000)
        return "This file is too small for\na SNES game.";
    if (snes_rom_coprocessor(rom, size) == SNES_COPRO_GSU)
        return "Games with the Super FX chip\ndon't run here.";
    uint8_t *ram = calloc(1, 0x20000);
    g_ppu_vram = snes_core_fast_memory(0x10000); // First, while there is a large piece of it
    snes = ram && g_ppu_vram ? snes_init(ram) : NULL;
    if (!snes || !snes->cpu || !snes->apu || !snes->ppu || !snes->cart || !pic_init())
        return "Not enough memory.";
    idle_alloc();
    if (!snes_loadRom(snes, rom, size))
        return "This doesn't look like\na SNES game.";
    spin_reset();
    idle_reset();
    return NULL;
}

bool snes_core_is_pal(void)
{
    return snes->pal;
}

void snes_core_reset(bool hard)
{
    snes_reset(snes, hard);
    spin_reset();
    idle_reset();
}

void snes_core_frame(uint16_t *picture, int buttons, bool draw)
{
    snes->input1->currentState = buttons;
    pic_begin(snes->ppu, draw ? picture : NULL);
    run_frame(snes);
    pic_end(snes->ppu); // For a frame without a vertical blank, if there is one
}

void snes_core_sound(int16_t *stereo, int samples)
{
    snes_setSamples(snes, stereo, samples);
}

void snes_core_set_helper(void (*wake)(void))
{
    snes_apu_wake = wake;
}

bool snes_core_help(void)
{
    return snes_helpApu(snes);
}

void snes_core_set_drawer(void (*wake)(void), void (*finished)(uint16_t *picture))
{
    pic_set_helper(wake, finished);
}

bool snes_core_draw(void)
{
    return pic_help(snes->ppu);
}

int snes_core_unfinished(void)
{
    return pic_unfinished();
}

void snes_core_finish(void)
{
    pic_take(snes->ppu);
}

typedef struct
{
    FILE *file;
    size_t size;
    bool unpadded; // the file is without saved_padding
    bool failed;
} stream_t;

static void count_part(void *ctx, void *data, size_t size)
{
    ((stream_t *)ctx)->size += size;
}

static void write_part(void *ctx, void *data, size_t size)
{
    stream_t *s = ctx;
    s->failed |= size && fwrite(data, size, 1, s->file) != 1;
}

static void read_part(void *ctx, void *data, size_t size)
{
    stream_t *s = ctx;
    if (data == saved_padding && s->unpadded)
        return;
    s->failed |= size && fread(data, size, 1, s->file) != 1;
}

static void stream_state(SaveLoadFunc *func, stream_t *s)
{
    snes_saveload(snes, func, s);
    // The core leaves the pads' shift registers out, and some games read them bit by bit
    Input *pads[] = {snes->input1, snes->input2};
    for (int i = 0; i < 2; i++)
    {
        func(s, &pads[i]->latchLine, sizeof(pads[i]->latchLine));
        func(s, &pads[i]->latchedState, sizeof(pads[i]->latchedState));
    }
}

bool snes_core_save(const char *filename)
{
    stream_t s = {0};
    stream_state(&count_part, &s);
    uint32_t head[3] = {STATE_MAGIC, STATE_VERSION, s.size};
    if (!(s.file = fopen(filename, "wb")))
        return false;
    write_part(&s, head, sizeof(head));
    stream_state(&write_part, &s);
    return fclose(s.file) == 0 && !s.failed;
}

bool snes_core_load(const char *filename)
{
    stream_t s = {0};
    uint32_t head[3];
    if (!(s.file = fopen(filename, "rb")))
        return false;
    // Everything is checked before the running game is touched
    stream_state(&count_part, &s);
    bool ok = fread(head, sizeof(head), 1, s.file) == 1 && head[0] == STATE_MAGIC && head[1] == STATE_VERSION &&
              (head[2] == s.size || head[2] == s.size - sizeof(saved_padding)) && // the second: test versions before 1.0.20
              fseek(s.file, 0, SEEK_END) == 0 && ftell(s.file) == sizeof(head) + head[2] &&
              fseek(s.file, sizeof(head), SEEK_SET) == 0;
    if (ok)
    {
        s.unpadded = head[2] != s.size;
        stream_state(&read_part, &s);
        ok = !s.failed;
        spin_reset();
        idle_reset();
    }
    fclose(s.file);
    return ok;
}
