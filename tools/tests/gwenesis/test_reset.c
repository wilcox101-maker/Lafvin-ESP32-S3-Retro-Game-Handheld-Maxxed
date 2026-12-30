// Checks the Mega Drive's Z80 where games stopped: its reset line, and reads outside its own memory. Run by run.sh.
#define main run_game
#include "run_game.c"
#undef main

int main(void)
{
    static uint8_t vram[0x10000 + 64], rom[0x10000];
    VRAM = vram;
    load_cartridge(rom, sizeof(rom));
    power_on(), reset_emulation();
    // loop: ld a,(1000h) / inc a / ld (1000h),a / jr loop, after some instructions only a start runs
    static const uint8_t code[] = {0x21, 0x00, 0x11, 0x34, 0x3A, 0x00, 0x10, 0x3C, 0x32, 0x00, 0x10, 0x18, 0xF7};
    memcpy(ZRAM, code, sizeof(code));
    int t = 0;
    z80_write_ctrl(0x1200, 0), z80_write_ctrl(0x1200, 1);
    for (int i = 0; i < 10; i++)
        z80_run(t += 1000 * 15), z80_write_ctrl(0x1200, 1); // As SGDK's start-up does while it waits
    int starts = ZRAM[0x1100];
    z80_write_ctrl(0x1200, 0), z80_write_ctrl(0x1200, 1), z80_run(t += 1000 * 15);
    printf("released again without being held: %d start, want 1\nheld and released: %d starts, want 2\n", starts, ZRAM[0x1100]);
    int bad = starts != 1 || ZRAM[0x1100] != 2;

    // ld sp,8004h / pop hl / ld (1200h),hl: sound drivers read the cartridge this way
    static const uint8_t pop[] = {0x31, 0x04, 0x80, 0xE1, 0x22, 0x00, 0x12, 0x18, 0xFE};
    memcpy(ZRAM, pop, sizeof(pop));
    rom[5] = 0x12, rom[4] = 0x34; // Bytes 4 and 5; the ROM is kept with each pair swapped
    z80_write_ctrl(0x1200, 0), z80_write_ctrl(0x1200, 1), z80_run(t += 1000 * 15);
    printf("POP from the cartridge: %02X %02X, want 12 34\n", ZRAM[0x1200], ZRAM[0x1201]);
    return bad || ZRAM[0x1200] != 0x12 || ZRAM[0x1201] != 0x34;
}
