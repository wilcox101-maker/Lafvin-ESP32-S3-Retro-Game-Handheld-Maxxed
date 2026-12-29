// Host test for the Game Boy window line counter in retro-core/components/gnuboy/lcd.c.
// What it rests on: Pan Docs, "Window" (https://gbdev.io/pandocs/Window.html): the window starts
// once LY has matched WY in a frame, and its own line counter only advances on lines where the
// window was drawn. No game ROM is used: the picture is made of three plain tiles written here.
//   G=retro-core/components/gnuboy; cc -Wall -I$G tools/tests/test_gb_window.c $G/lcd.c $G/hw.c $G/cpu.c $G/sound.c $G/gnuboy.c -o /tmp/test_gb_window && /tmp/test_gb_window
#include <stdio.h>
#include <string.h>
#include "gnuboy.h"
#include "hw.h"
#include "lcd.h"

static int failures;
#define CHECK(cond, name) do { printf("%s  %s\n", (cond) ? "ok  " : "FAIL", name); if (!(cond)) failures++; } while (0)

static uint8_t screen[GB_WIDTH * GB_HEIGHT];
static void (*line_hook)(int line);

// Window pixels carry bit 2 (lcd.c marks them for the palette); the low two bits are the colour.
// Window map row r is filled with tile 1 + r % 3, and tile n is one flat colour n.
// Returns the colour of the window at this line, or 0 where the background shows.
static int window_colour(int line)
{
    uint8_t pix = screen[line * GB_WIDTH + 80];
    return (pix & 4) ? (pix & 3) : 0;
}

static void run_frame(bool draw)
{
    GB.video.enabled = draw;
    memset(screen, 0, sizeof(screen));
    // Step the LCD one state at a time; no CPU runs. A line is drawn when "search" ends.
    do {
        if ((R_STAT & 3) == 2 && line_hook)
            line_hook(R_LY);
        gb_lcd_emulate(GB.cycles > 0 ? GB.cycles : 1);
    } while (!((R_STAT & 3) == 2 && R_LY == 0));
}

static void setup(void)
{
    gb_lcd_reset(true);
    for (int tile = 1; tile <= 3; tile++)
        for (int row = 0; row < 8; row++)
        {
            GB.vbanks[0][tile * 16 + row * 2 + 0] = (tile & 1) ? 0xFF : 0x00;
            GB.vbanks[0][tile * 16 + row * 2 + 1] = (tile & 2) ? 0xFF : 0x00;
        }
    for (int row = 0; row < 32; row++)
        memset(&GB.vbanks[0][0x1C00 + row * 32], 1 + row % 3, 32); // window map at 9C00
    R_SCX = R_SCY = 0;
    R_WX = 7;
    R_LY = 0;
    R_STAT = 2;
    GB.cycles = 40;
}

#define LCDC_ON 0x80
#define LCDC_WINDOW 0x20 | 0x40 // window on, window map at 9C00
#define LCDC_BASE (LCDC_ON | 0x10 | 0x01)

static void hook_plain(int line) { (void)line; }
static void hook_gap(int line)
{
    // Window on for lines 0-15, off for 16-79, on again from 80
    R_LCDC = (line >= 16 && line < 80) ? LCDC_BASE : (LCDC_BASE | LCDC_WINDOW);
}
static void hook_late_wy(int line)
{
    if (line == 50)
        R_WY = 60;
}
static void hook_missed_wy(int line)
{
    if (line == 50)
        R_WY = 10; // line 10 has already gone by: no window this frame
}

int main(void)
{
    if (gnuboy_init(32000, GB_AUDIO_STEREO_S16, GB_PIXEL_PALETTED, NULL, NULL) < 0)
        return 2;
    GB.hwtype = GB_HW_DMG;
    gnuboy_set_framebuffer(screen);

    // 1: a window that is simply on from line 40 (what the old code also got right)
    setup();
    R_LCDC = LCDC_BASE | LCDC_WINDOW;
    R_WY = 40;
    line_hook = hook_plain;
    run_frame(true);
    CHECK(window_colour(39) == 0, "plain: no window above WY");
    CHECK(window_colour(40) == 1 && window_colour(47) == 1, "plain: first window row at WY");
    CHECK(window_colour(48) == 2 && window_colour(56) == 3 && window_colour(64) == 1, "plain: rows follow on");
    run_frame(true);
    CHECK(window_colour(40) == 1 && window_colour(48) == 2, "plain: second frame starts over");

    // 2: window switched off for part of the frame, then on again
    setup();
    R_WY = 0;
    line_hook = hook_gap;
    run_frame(true);
    CHECK(window_colour(0) == 1 && window_colour(8) == 2, "gap: rows 0 and 1 before the gap");
    CHECK(window_colour(16) == 0 && window_colour(79) == 0, "gap: background inside the gap");
    CHECK(window_colour(80) == 3, "gap: row 2 right after the gap (not row 10)");
    CHECK(window_colour(88) == 1 && window_colour(96) == 2, "gap: rows 3 and 4 follow");

    // 3: a frame that is not drawn must not disturb the next one
    run_frame(false);
    run_frame(true);
    CHECK(window_colour(80) == 3 && window_colour(88) == 1, "gap: same after a skipped frame");

    // 4: WY written during the frame
    setup();
    R_LCDC = LCDC_BASE | LCDC_WINDOW;
    R_WY = 200;
    line_hook = hook_late_wy;
    run_frame(true);
    CHECK(window_colour(59) == 0 && window_colour(60) == 1 && window_colour(68) == 2, "WY set mid-frame to a line still to come");
    setup();
    R_LCDC = LCDC_BASE | LCDC_WINDOW;
    R_WY = 200;
    line_hook = hook_missed_wy;
    run_frame(true);
    CHECK(window_colour(60) == 0 && window_colour(143) == 0, "WY set mid-frame to a line already past");

    printf("%s\n", failures ? "FAILED" : "all passed");
    return failures != 0;
}
