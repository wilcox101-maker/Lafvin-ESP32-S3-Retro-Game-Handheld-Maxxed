// Plays a Mega Drive game with Gwenesis on a PC, without a screen, and prints three checksums over all frames: of the
// picture, of the sound, and of the machine's memory. Buttons are pressed by a fixed pattern. Run by games.sh.
//   run_game <game> <frames> [-w state frame] [-r state frame] [-p picture.ppm] [-v]
// The frame loop is that of gwenesis/main/main.c with every frame drawn.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <gwenesis.h>

#define SAMPLES (53267 / 60 + 1)
extern unsigned char *VRAM, gwenesis_vdp_regs[0x20], ZRAM[];
extern unsigned short gwenesis_vdp_status;
extern unsigned int screen_width, screen_height;
extern unsigned short CRAM565[256], CRAM[], VSRAM[];
extern int hint_pending;
int system_clock, scan_line, frame_counter;
int16_t gwenesis_sn76489_buffer[SAMPLES * 2], gwenesis_ym2612_buffer[SAMPLES * 2];
int sn76489_index, sn76489_clock, ym2612_index, ym2612_clock;

static uint32_t picture, sound, memory;
static void add(uint32_t *sum, const void *data, size_t size)
{
    for (const uint8_t *p = data; size--; p++)
        *sum = (*sum ^ *p) * 16777619u;
}

// Saved states: name, length, data
static FILE *state;
SaveState *saveGwenesisStateOpenForRead(const char *name) { return (void *)1; }
SaveState *saveGwenesisStateOpenForWrite(const char *name) { return (void *)1; }
void saveGwenesisStateSetBuffer(SaveState *s, const char *name, void *data, int length)
{
    char key[28] = {0};
    strncpy(key, name, 27);
    fwrite(key, 28, 1, state), fwrite(&length, 4, 1, state), fwrite(data, length, 1, state);
}
void saveGwenesisStateGetBuffer(SaveState *s, const char *name, void *data, int length)
{
    char key[28] = {0};
    int size = 0;
    if (!fread(key, 28, 1, state) || !fread(&size, 4, 1, state) || strcmp(key, name))
        exit(printf("state: %s expected, %s found\n", name, key));
    int n = size < length ? size : length;
    fread(data, n, 1, state), fseek(state, size - n, SEEK_CUR);
}
int saveGwenesisStateGet(SaveState *s, const char *name)
{
    int value = 0;
    saveGwenesisStateGetBuffer(s, name, &value, 4);
    return value;
}
void saveGwenesisStateSet(SaveState *s, const char *name, int value) { saveGwenesisStateSetBuffer(s, name, &value, 4); }
void gwenesis_io_get_buttons() {}

static void frame(void)
{
    int lines = REG1_PAL ? LINES_PER_FRAME_PAL : LINES_PER_FRAME_NTSC, hint_counter = gwenesis_vdp_regs[10];
    screen_width = REG12_MODE_H40 ? 320 : 256;
    screen_height = REG1_PAL ? 240 : 224;
    gwenesis_vdp_render_config();
    system_clock = zclk = ym2612_clock = ym2612_index = sn76489_clock = sn76489_index = 0;
    for (scan_line = 0; scan_line < lines;)
    {
        m68k_run(system_clock + VDP_CYCLES_PER_LINE);
        z80_run(system_clock + VDP_CYCLES_PER_LINE);
        if (scan_line < screen_height)
            gwenesis_vdp_render_line(scan_line);
        if (scan_line == 0 || scan_line > screen_height)
            hint_counter = REG10_LINE_COUNTER;
        if (--hint_counter < 0)
        {
            if (REG0_LINE_INTERRUPT != 0 && scan_line <= screen_height)
            {
                hint_pending = 1;
                if ((gwenesis_vdp_status & STATUS_VIRQPENDING) == 0)
                    m68k_update_irq(4);
            }
            hint_counter = REG10_LINE_COUNTER;
        }
        scan_line++;
        if (scan_line == screen_height)
        {
            if (REG1_VBLANK_INTERRUPT != 0)
            {
                gwenesis_vdp_status |= STATUS_VIRQPENDING;
                m68k_set_irq(6);
            }
            z80_irq_line(1);
        }
        if (scan_line == screen_height + 1)
            z80_irq_line(0);
        system_clock += VDP_CYCLES_PER_LINE;
    }
    gwenesis_SN76489_run(system_clock);
    ym2612_run(system_clock);
    m68k.cycles -= system_clock;
    frame_counter++;
}

int main(int argc, char **argv)
{
    const char *save = NULL, *resume = NULL, *ppm = NULL;
    int frames = atoi(argv[2]), save_at = -1, resume_at = 0, verbose = 0;
    for (int i = 3; i < argc; i++)
    {
        if (!strcmp(argv[i], "-w")) save = argv[++i], save_at = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-r")) resume = argv[++i], resume_at = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-p")) ppm = argv[++i];
        else if (!strcmp(argv[i], "-v")) verbose = 1;
    }
    static uint8_t screen[320 * 260], vram[0x10000 + 64];
    VRAM = vram;
    FILE *f = fopen(argv[1], "rb");
    if (!f)
        return printf("cannot open %s\n", argv[1]), 1;
    fseek(f, 0, SEEK_END);
    size_t size = ftell(f);
    uint8_t *rom = calloc(1, 0x1000000); // Some games read past their end; zeros there make runs comparable
    rewind(f), fread(rom, size, 1, f), fclose(f);
    load_cartridge(rom, size);
    power_on();
    reset_emulation();
    gwenesis_vdp_set_buffer(screen + 160);
    if (resume)
        state = fopen(resume, "rb"), gwenesis_load_state(), fclose(state);
    uint32_t seed = 12345;
    clock_t t = clock();
    for (int n = 1; n <= frames; n++)
    {
        if (n % 15 == 1)
        {
            seed = seed * 1103515245 + 12345;
            int pad = seed >> 16 & (seed >> 22 | 0x70);
            for (int i = 0; i < 8; i++)
                pad >> i & 1 && (i != 7 || n % 120 < 15) ? gwenesis_io_pad_press_button(0, i) : gwenesis_io_pad_release_button(0, i);
        }
        if (n <= resume_at)
            continue;
        frame();
        add(&picture, screen + 160, 320 * 240), add(&picture, CRAM565, sizeof(CRAM565));
        add(&sound, gwenesis_ym2612_buffer, ym2612_index * 2), add(&sound, gwenesis_sn76489_buffer, sn76489_index * 2);
        add(&memory, VRAM, 0x10000), add(&memory, M68K_RAM, 0x10000), add(&memory, ZRAM, 0x2000);
        add(&memory, gwenesis_vdp_regs, 0x20);
        for (int i = 0; i <= M68K_REG_SR; i++)
        {
            unsigned v = m68k_get_reg(i);
            add(&memory, &v, 4);
        }
        if (verbose)
            printf("%d %08x %08x %08x\n", n, picture, sound, memory);
        if (n == save_at)
        {
            state = fopen(save, "wb"), gwenesis_save_state(), fclose(state);
            picture = sound = memory = 0; // So that a run resumed here can be compared
        }
    }
    printf("%08x %08x %08x\n", picture, sound, memory);
    fprintf(stderr, "%.2f s\n", (double)(clock() - t) / CLOCKS_PER_SEC);
    if (ppm)
    {
        f = fopen(ppm, "wb");
        fprintf(f, "P6 %d %d 255\n", screen_width, screen_height);
        for (int y = 0; y < screen_height; y++)
            for (int x = 0; x < screen_width; x++)
            {
                unsigned c = CRAM565[screen[160 + y * 320 + x]];
                fputc(c >> 11 << 3, f), fputc((c >> 5 & 63) << 2, f), fputc((c & 31) << 3, f);
            }
        fclose(f);
    }
    return 0;
}
