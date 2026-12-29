// Saves a state while a note plays, or loads it, then prints a checksum of the sound that follows. Run by run.sh, which
// saves and loads in two runs: the program then sits at another address, as another build of the firmware does.
//   test_saves w|r <state>
#define main run_game
#include "run_game.c"
#undef main

static void reg(int a, int v) { YM2612Write(0, a, 0), YM2612Write(1, v, 0); }

int main(int argc, char **argv)
{
    static uint8_t vram[0x10000 + 64], rom[0x10000];
    VRAM = vram;
    load_cartridge(rom, sizeof(rom));
    power_on(), reset_emulation();
    state = fopen(argv[2], *argv[1] == 'w' ? "wb" : "rb");
    if (*argv[1] == 'w')
    {
        for (int s = 0; s < 16; s += 4) // Four operators in a row, detuned, on channel 1
            reg(0x30 + s, 0x31 + s), reg(0x40 + s, 0x18), reg(0x50 + s, 0x1F), reg(0x80 + s, 0x0F);
        reg(0xB0, 0x20), reg(0xB4, 0xC0), reg(0xA4, 0x22), reg(0xA0, 0x69), reg(0x28, 0xF0);
        ym2612_run(100000);
        gwenesis_save_state();
    }
    else
        gwenesis_load_state();
    fclose(state);
    ym2612_index = ym2612_clock = 0;
    ym2612_run(800000);
    add(&sound, gwenesis_ym2612_buffer, ym2612_index * 2);
    printf("sound %08x\n", sound);
    return sound == 0;
}
