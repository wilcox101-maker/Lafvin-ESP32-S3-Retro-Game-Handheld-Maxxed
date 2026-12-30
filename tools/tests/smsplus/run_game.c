// Plays a game with SMS Plus on a PC, without a screen, and prints two checksums over all frames: of what can be
// seen and heard (picture, colours, sound), and of the machine's memory (video memory and registers, RAM). Buttons are pressed by a fixed pattern.
//   run_game <game> <console> <frames> [-w state frame] [-r state frame] [-p picture.ppm] [-b coleco.rom] [-v]
// console: 0 by the file (SMS, GG), 5 SG-1000, 6 ColecoVision
#include <time.h>
#include "shared.h"

static uint32 seen, memory;
static void add(uint32 *sum, const void *data, size_t size)
{
    for (const uint8 *p = data; size--; p++)
        *sum = (*sum ^ *p) * 16777619u;
}

int main(int argc, char **argv)
{
    const char *save = NULL, *resume = NULL, *picture = NULL, *bios = NULL;
    int frames = atoi(argv[3]), save_at = -1, resume_at = 0, verbose = 0;
    for (int i = 4; i < argc; i++)
    {
        if (!strcmp(argv[i], "-w")) save = argv[++i], save_at = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-r")) resume = argv[++i], resume_at = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-p")) picture = argv[++i];
        else if (!strcmp(argv[i], "-b")) bios = argv[++i];
        else if (!strcmp(argv[i], "-v")) verbose = 1;
    }
    system_reset_config();
    option.sndrate = 32000, option.overscan = 0, option.extra_gg = 0, option.tms_pal = 0;
    option.console = atoi(argv[2]);
    if (bios)
    {
        coleco.rom = calloc(1, 0x2000);
        FILE *f = fopen(bios, "rb");
        fread(coleco.rom, 1, 0x2000, f), fclose(f);
    }
    if (!load_rom_file(argv[1]))
        return printf("cannot load %s\n", argv[1]), 1;
    static uint8 screen[SMS_WIDTH * 256];
    bitmap.width = SMS_WIDTH, bitmap.height = 256, bitmap.pitch = SMS_WIDTH, bitmap.data = screen;
    system_poweron();
    if (resume)
    {
        FILE *f = fopen(resume, "rb");
        system_load_state(f), fclose(f);
    }
    uint32 seed = 12345;
    int pad = 0, keys = 0;
    clock_t t = clock();
    for (int n = 1; n <= frames; n++)
    {
        if (n % 15 == 1)
        {
            seed = seed * 1103515245 + 12345;
            pad = seed >> 16 & 0x3F & (seed >> 22 | 0x30);
            keys = seed >> 24;
        }
        if (n <= resume_at)
            continue;
        input.pad[0] = pad, input.pad[1] = 0;
        input.system = n % 600 == 300 ? INPUT_PAUSE : (keys & 7) == 0 ? INPUT_START : 0;
        if (option.console == 6)
            coleco.keypad[0] = (keys & 3) == 0 ? 1 : 0xFF, coleco.keypad[1] = 0xFF, input.system = 0;
        system_frame(0);
        add(&seen, screen, sizeof(screen)), add(&seen, vdp.cram, sizeof(vdp.cram));
        for (int i = 0; i < 2; i++)
            add(&seen, snd.stream[i], snd.sample_count * sizeof(*snd.stream[i]));
        add(&memory, vdp.vram, 0x4000), add(&memory, vdp.reg, sizeof(vdp.reg)), add(&memory, sms.wram, 0x2000);
        if (verbose)
            printf("%d %08x %08x\n", n, seen, memory);
        if (n == save_at)
        {
            FILE *f = fopen(save, "wb");
            system_save_state(f), fclose(f);
            seen = memory = 0; // So that a run resumed here can be compared
        }
    }
    printf("%08x %08x\n", seen, memory);
    fprintf(stderr, "%.2f s\n", (double)(clock() - t) / CLOCKS_PER_SEC);
    if (picture)
    {
        static uint16 pal[256];
        for (int i = 0; i < PALETTE_SIZE; i++)
            palette_sync(i);
        render_copy_palette(pal);
        FILE *f = fopen(picture, "wb");
        fprintf(f, "P6 %d 192 255\n", SMS_WIDTH);
        for (int i = 0; i < SMS_WIDTH * 192; i++)
        {
            unsigned c = pal[screen[i]];
            c = (c >> 8 | c << 8) & 0xFFFF;
            fputc(c >> 11 << 3, f), fputc((c >> 5 & 63) << 2, f), fputc((c & 31) << 3, f);
        }
        fclose(f);
    }
    return 0;
}
