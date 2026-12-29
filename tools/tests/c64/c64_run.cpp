// Runs the kit's C64 core on a PC: one program, scripted input, pictures and sound to files.
//   c64_run <folder with ROM files> <game or -> <frames> [options]
//     -pic <n> <file.ppm>        write the picture after frame n (may be repeated)
//     -hold <from> <to> <keys>   joystick in port 2: u d l r f; "1" in front = port 1
//     -wav <file>                write the sound
//     -drive                     run the 1541's own processor and ROM
//     -hurry                     leave out 9 of 10 pictures while a tape loads, as the kit does
//     -next <n>                  at frame n: put in the next tape or disk of the game
//     -state <n> <file>          at frame n: save, run 50 frames, load, run them again, compare
// Build: tools/tests/c64/build.sh
#include "sysdeps.h"
#include "main.h"
#include "C64.h"
#include "Prefs.h"
#include "1541d64.h"
#include "Display.h"
#include "VIC.h"
#include "esp32_platform.h"
#include "c64_media.h"
#include <chrono>
#include <vector>

C64 *TheC64;
std::string ESP32_AutoStartFile;
static uint8_t frame[DISPLAY_X * DISPLAY_Y];
static uint8_t joy[2] = {0xff, 0xff};

void *ESP32_AllocFast(size_t n) { return malloc(n); }
void *ESP32_AllocSlow(size_t n) { return malloc(n); }
uint8_t *FrodoFrameBuffer() { return frame; }
void FrodoNotify(const std::string &t) { printf("note: %s\n", t.c_str()); }
void FrodoDriveLED(int) {}
void FrodoPollInput(uint8_t &a, uint8_t &b, uint8_t *, uint8_t *) { a = joy[0]; b = joy[1]; }
uint32_t FrodoCRC32(const uint8_t *d, size_t n)
{
    uint32_t c = ~0u;
    while (n--) { c ^= *d++; for (int i = 0; i < 8; ++i) c = (c >> 1) ^ (0xEDB88320u & -(c & 1)); }
    return ~c;
}

static const uint8_t pal[16][3] = {{0,0,0},{255,255,255},{129,51,56},{117,206,200},{142,60,151},{86,172,77},{46,44,155},{237,241,113},
    {142,80,41},{85,56,0},{196,108,113},{74,74,74},{123,123,123},{169,255,159},{112,109,235},{178,178,178}};

static void picture(const char *file)
{
    FILE *f = fopen(file, "wb");
    fprintf(f, "P6 320 240 255\n");
    for (int y = 0; y < 240; ++y)
        for (int x = 0; x < 320; ++x)
            fwrite(pal[frame[(y + 16) * DISPLAY_X + x + 32] & 15], 3, 1, f);
    fclose(f);
}

static void screen_text()
{
    for (int y = 0; y < 25; ++y) {
        char l[41]; int n = 40;
        for (int x = 0; x < 40; ++x) {
            uint8_t c = TheC64->RAM[0x400 + y * 40 + x] & 0x7f;
            l[x] = c == 0 ? '@' : c <= 26 ? 'A' + c - 1 : (c >= 0x20 && c <= 0x3f) ? c : '.';
        }
        while (n && l[n - 1] == ' ') --n;
        l[n] = 0;
        if (n) printf("  |%s\n", l);
    }
}

int main(int argc, char **argv)
{
    if (argc < 4) { fprintf(stderr, "see the top of c64_run.cpp\n"); return 2; }
    struct Pic { int n; const char *f; }; struct Hold { int a, b; const char *k; };
    std::vector<Pic> pics; std::vector<Hold> holds; const char *wav = nullptr, *state = nullptr; int state_at = -1; bool drive = false, hurry = false;
    int next_at = -1;
    for (int i = 4; i < argc; ++i) {
        std::string o = argv[i];
        if (o == "-pic") { pics.push_back({atoi(argv[i + 1]), argv[i + 2]}); i += 2; }
        else if (o == "-hold") { holds.push_back({atoi(argv[i + 1]), atoi(argv[i + 2]), argv[i + 3]}); i += 3; }
        else if (o == "-wav") wav = argv[++i];
        else if (o == "-state") { state_at = atoi(argv[i + 1]); state = argv[i + 2]; i += 2; }
        else if (o == "-drive") drive = true;
        else if (o == "-hurry") hurry = true;
        else if (o == "-next") next_at = atoi(argv[++i]);
    }
    ROMPaths roms;
    std::string missing;
    if (!c64_find_roms(argv[1], roms, missing)) { fprintf(stderr, "missing: %s\n", missing.c_str()); return 2; }
    ThePrefs.ROMSetDefs["user"] = roms; ThePrefs.ROMSet = "user";
    ThePrefs.Emul1541Proc = false; ThePrefs.FastReset = true; ThePrefs.SIDType = SIDTYPE_DIGITAL_6581;
    std::string game = argv[2], error;
    const bool ok = c64_insert(game == "-" ? "" : game, drive, error);
    if (!ok) { fprintf(stderr, "%s\n", error.c_str()); return 1; }
    TheC64 = new C64;
    TheC64->Run();
    printf("KERNAL %s, BASIC %s\n", TheC64->KernalKnown() ? "known" : "other", TheC64->BasicKnown() ? "known" : "other");
    int16_t sound[640];
    std::vector<int16_t> all;
    const int frames = atoi(argv[3]);
    double secs = 0;
    bool was_loading = false;
    for (int n = 1; n <= frames; ++n) {
        joy[0] = joy[1] = 0xff;
        for (auto &h : holds) if (n >= h.a && n < h.b) {
            int port = 1;
            for (const char *k = h.k; *k; ++k)
                switch (*k) { case '1': port = 0; break; case 'u': joy[port] &= ~1; break; case 'd': joy[port] &= ~2; break;
                    case 'l': joy[port] &= ~4; break; case 'r': joy[port] &= ~8; break; case 'f': joy[port] &= ~16; break; }
        }
        c64_media_frame(TheC64, n);
        if (n == next_at) {
            const bool tape = !ThePrefs.TapePath.empty();
            const std::string next = NextDiskImageFile(tape ? ThePrefs.TapePath : ThePrefs.DrivePath[0]);
            printf("frame %d: %s\n", n, next.c_str());
            tape ? c64_change_tape(TheC64, next) : c64_change_disk(TheC64, next);
        }
        const bool loading = TheC64->TapeLoading();
        if (loading != was_loading) printf("frame %d: tape %s\n", n, loading ? "loading" : "not in use");
        was_loading = loading;
        TheC64->SkipPicture(hurry && loading && n % 10);
        auto t = std::chrono::steady_clock::now();
        TheC64->EmulateFrame(sound, 640);
        secs += std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count();
        if (wav) all.insert(all.end(), sound, sound + 640);
        for (auto &p : pics) if (p.n == n) picture(p.f);
        if (n == state_at) {
            std::string e;
            if (!TheC64->SaveSnapshot(state, e)) { printf("save: %s\n", e.c_str()); return 1; }
            static uint8_t was_ram[65536], was_frame[sizeof(frame)];
            for (int pass = 0; pass < 2; ++pass) {
                if (pass && !TheC64->LoadSnapshot(state, &ThePrefs, e)) { printf("load: %s\n", e.c_str()); return 1; }
                for (int i = 0; i < 50; ++i) TheC64->EmulateFrame(sound, 640);
                if (!pass) { memcpy(was_ram, TheC64->RAM, 65536); memcpy(was_frame, frame, sizeof(frame)); }
            }
            int ram_diff = 0, pic_diff = 0;
            for (int i = 0; i < 65536; ++i) if (was_ram[i] != TheC64->RAM[i]) { ++ram_diff; if (ram_diff <= 3) printf("  $%04x %02x %02x\n", i, was_ram[i], TheC64->RAM[i]); }
            for (size_t i = 0; i < sizeof(frame); ++i) pic_diff += was_frame[i] != frame[i];
            printf("state: %d bytes of RAM and %d pixels differ one second after loading\n", ram_diff, pic_diff);
        }
    }
    screen_text();
    printf("%d frames, %.3f ms each, RAM %08x picture %08x\n", frames, secs * 1000 / frames, FrodoCRC32(TheC64->RAM, 65536), FrodoCRC32(frame, sizeof(frame)));
    if (wav) {
        FILE *f = fopen(wav, "wb"); uint32_t n = all.size() * 2, h[11] = {0x46464952, n + 36, 0x45564157, 0x20746d66, 16, 0x10001, 32000, 64000, 0x100002, 0x61746164, n};
        fwrite(h, 44, 1, f); fwrite(all.data(), 2, all.size(), f); fclose(f);
    }
}
