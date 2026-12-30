// What extras/kit does for an app, for the tests on a PC. MIT licence, see extras/LICENCE.txt.
#include <kit.h>
#include <stdio.h>
#include <unistd.h>

bool kit_card_ready(void) { return access("card", F_OK) == 0; }
const char *kit_file(void) { return ""; }

void kit_fill(uint16_t *screen, int x, int y, int width, int height, uint16_t color) // as in kit_screen.c
{
    for (int row = y < 0 ? 0 : y; row < y + height && row < KIT_HEIGHT; row++)
        for (int col = x < 0 ? 0 : x; col < x + width && col < KIT_WIDTH; col++)
            screen[row * KIT_WIDTH + col] = color;
}

#ifndef NO_MAIN
int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    kit_main();
    puts("TEST end: kit_main returned");
    return 0;
}
#endif
