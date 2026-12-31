// Runs an Ultimate Pinball table (the user's own EXE and BNK files) on the x86 interpreter, with a small
// stand-in for the Windows functions the tables call. All 40 tables import the same functions.
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define WINPIN_RATE 22050
#define WINPIN_FPS 60

typedef struct
{
    int width, height, pitch;
    const uint8_t *pixels;         // 8 bits a pixel
    const uint32_t *palette;       // 0x00RRGGBB
    int palette_changes;
} winpin_screen_t;

// Before winpin_open: hold only `bytes` of the program's memory, the rest in a swap file (0: a temporary file).
// Not called, or 0 bytes: everything stays in memory.
// `spare` bytes more are used too while there is memory for them; winpin_lend(true) gives those back for something else
// (their pages go to the swap file, up to some seconds on the kit), winpin_lend(false) takes them again.
void winpin_resident(uint32_t bytes, uint32_t spare, const char *swap_file);
void winpin_lend(bool away);
// Before winpin_open, with winpin_resident: this much memory more for packed pages, which come back faster than from the
// swap file.
void winpin_pool(uint32_t bytes);
// `mem_size` bytes hold the program, its heap and its stacks. Returns false and sets winpin_error().
bool winpin_open(const char *folder, const char *exe, uint32_t mem_size);
void winpin_close(void);
const char *winpin_error(void);
// Runs up to the next screen refresh. False when the program ended or failed.
bool winpin_frame(void);
// The same in pieces, for a machine that must stay awake while a table loads: runs at most `budget` instructions
// of the main program. 1: reached the refresh, 0: not yet (call again), -1: ended or failed.
int winpin_step(uint64_t budget);
// Pictures a second from now on, WINPIN_FPS or an even part of it (30). The table's things move further between two
// pictures, in as many small steps as before, so the game keeps its speed. After winpin_open; false: not possible.
bool winpin_rate(int fps);
const winpin_screen_t *winpin_screen(void);
// With false, `pixels` stays empty and no copy of the picture is made each frame; read rows instead.
void winpin_keep_picture(bool keep);
// Copies one row of the current picture (`width` bytes). False before the first picture.
bool winpin_screen_row(int y, uint8_t *to);
// Has the next picture drawn at half size (320x240, RGB565 with the high byte first) while the table runs; it is
// ready when winpin_step returns 1. Only what changed since the same buffer's last picture is drawn, so give the same
// two buffers in turn, and 0 for a picture nobody will see. Needs winpin_keep_picture(false) and a 640x480 or 800x600 table.
void winpin_target(uint16_t *picture);
void winpin_audio(int16_t *stereo, int frames);
// The 640x480 picture files of Eval and World War hold pictures for 800x600 and crash the game, so these two need the
// larger mode ("Screen mode" 2). Returns the picture file that takes, or 0 for every other table.
const char *winpin_big_pictures(const char *exe);
// Fills the gaps between the dots of the score panel in 800x600, which would only make it dim at the kit's size
void winpin_solid_panel(bool on);
// DirectInput scan codes
void winpin_key(int scancode, bool down);
// String settings the table reads from the registry; set before winpin_open's first frame
void winpin_setting(const char *name, const char *value);
// The table's high scores and options are settings it writes itself. Load them from a text file before
// winpin_open; save them when winpin_settings_serial() has changed (it counts the table's writes).
bool winpin_settings_load(const char *file);
bool winpin_settings_save(const char *file);
uint32_t winpin_settings_serial(void);

typedef struct
{
    uint32_t heap_used, heap_peak;
    uint64_t instructions;
    uint32_t file_bytes;
    uint32_t program_heap, sounds, surfaces, other;   // what heap_used is made of
    uint32_t page_reads, page_writes;                 // 4 KB pages fetched from and sent to the swap file
    uint32_t block_reads;                             // 4 KB blocks read from the table's own files
    uint32_t kept;                                    // how much of the program's memory can be held in memory now
    uint32_t packs, unpacks, packed_bytes;            // pages tried for the pool, pages back from it, size of those in it over time
    bool swap_direct;                                 // the swap file is used the fast way (always false on a PC)
} winpin_stats_t;
winpin_stats_t winpin_stats(void);
extern bool winpin_trace;
// False before winpin_open: the engine's own drawing routines run on the interpreter instead of ours
extern bool winpin_native;
