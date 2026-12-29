// Loads small made-up games into SMS Plus and checks what the game then sees. Run by loading.sh.
#include "shared.h"

static int bad;
#define CHECK(what, ok) do { int o = (ok); printf("%s: %s\n", what, o ? "ok" : "WRONG"); bad += !o; } while (0)

static uint8 rom[0x20000];

static void start(const char *name, int size, int console)
{
    FILE *f = fopen(name, "wb");
    fwrite(rom, size, 1, f), fclose(f);
    system_reset_config();
    option.sndrate = 32000, option.console = console;
    static uint8 screen[SMS_WIDTH * 256];
    bitmap.width = SMS_WIDTH, bitmap.height = 256, bitmap.pitch = SMS_WIDTH, bitmap.data = screen;
    if (!load_rom_file(name))
        exit(printf("%s: not loaded\n", name));
    system_poweron();
}

static uint8 peek(int address) { return cpu_readmap[address >> 10][address & 0x3FF]; }

int main(void)
{
    // A game that does not fill its last 16 KB, as homebrew often doesn't
    memset(rom, 0, sizeof(rom));
    for (int i = 0; i < 0x20000; i++)
        rom[i] = i ^ i >> 8;
    start("short.sms", 0x7FEB, 0);
    CHECK("32,747 bytes: the second 16 KB", peek(0x4000) == rom[0x4000] && peek(0x7FEA) == rom[0x7FEA]);
    CHECK("32,747 bytes: empty after the end", peek(0x7FEB) == 0);
    start("short.sms", 0x8000 + 0x1819, 0);
    CHECK("38,937 bytes: the third 16 KB", peek(0x8000) == rom[0x8000] && peek(0x9818) == rom[0x9818]);
    CHECK("38,937 bytes: empty after the end", peek(0x9819) == 0 && peek(0xBFFF) == 0);
    start("short.col", 0x2000, 6);
    CHECK("8 KB ColecoVision game: empty after the end", peek(0xA000) == 0 && peek(0xFFFF) == 0);
    // The 512 bytes some copiers put in front are left out
    start("header.sms", 0x8000 + 512, 0);
    CHECK("copier header", peek(0) == rom[512] && peek(0x7FFF) == rom[512 + 0x7FFF]);

    // Port 3E on a Master System: FF switches the cartridge off. A game that writes it by mistake goes on
    memset(rom, 0, sizeof(rom));
    static const uint8 mistake[] = {0xF3, 0x31, 0xF0, 0xDF, 0x3E, 0xFF, 0xD3, 0x06, 0x3E, 0x5A, 0x32, 0x00, 0xC1, 0x18, 0xFE};
    memcpy(rom, mistake, sizeof(mistake)), rom[0x7FFF] = 0x40, memcpy(rom + 0x7FF0, "TMR SEGA", 8);
    start("mistake.sms", 0x8000, 0);
    system_frame(0);
    CHECK("cartridge switched off by the game itself: goes on", sms.wram[0x100] == 0x5A);
    // A BIOS does it from RAM, switches itself back on with E3, and finds no cartridge after AB
    memset(rom, 0, 0x100);
    static const uint8 bios_start[] = {0xF3, 0x31, 0xF0, 0xDF, 0x21, 0x20, 0x00, 0x11, 0x00, 0xC2, 0x01, 0x20, 0x00,
        0xED, 0xB0, 0xC3, 0x00, 0xC2};
    static const uint8 in_ram[] = {0x3E, 0xEB, 0xD3, 0x3E, 0x3A, 0x00, 0x00, 0x32, 0x01, 0xC1, // off: read address 0
        0x3E, 0xAB, 0xD3, 0x3E, 0x3A, 0x00, 0x00, 0x32, 0x02, 0xC1,                            // the cartridge
        0x3E, 0xE3, 0xD3, 0x3E, 0x3A, 0x00, 0x00, 0x32, 0x03, 0xC1, 0x18, 0xFE};               // the BIOS
    memcpy(rom, bios_start, sizeof(bios_start)), memcpy(rom + 0x20, in_ram, sizeof(in_ram));
    start("bios.sms", 0x8000, 0);
    system_frame(0);
    CHECK("BIOS played as a game: off, no cartridge, itself again",
        sms.wram[0x101] != 0xF3 && sms.wram[0x102] != 0xF3 && sms.wram[0x103] == 0xF3);
    return bad != 0;
}
