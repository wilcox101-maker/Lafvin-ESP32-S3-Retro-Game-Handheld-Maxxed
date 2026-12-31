// Runs on a PC: the button sets of the SNES (retro-core/main/snes_buttons.h). Started by test_dialogs.sh, which also
// draws the message about them. MIT licence.
#include "rg_system.h"
#include <stdio.h>
#include <string.h>
#include "../../retro-core/components/free-snes/snes_core.h"
#include "../../retro-core/main/snes_buttons.h"

static int failed;
static void is(int set, uint32_t keys, int want, const char *what)
{
    int got = read_buttons(&KEYMAPS[set], keys);
    if (got != want)
        printf("FAILED %s: %03x instead of %03x\n", what, got, want), failed++;
}

int main(int argc, char **argv)
{
    char text[400];
    if (argc > 1) // As C strings for test_dialogs.c
    {
        for (int i = 0; i < KEYMAPS_COUNT; i++)
        {
            describe_buttons(&KEYMAPS[i], text, sizeof(text));
            printf("{\"Buttons in SNES games\", \"");
            for (char *c = text; *c; c++)
                *c == '\n' ? printf("\\n") : putchar(*c);
            printf("\", 1},\n");
        }
        return 0;
    }
    is(3, RG_KEY_A, SNES_PAD_B, "D: A"), is(3, RG_KEY_B, SNES_PAD_Y, "D: B");
    is(3, RG_KEY_START, SNES_PAD_START, "D: START"), is(3, RG_KEY_SELECT, SNES_PAD_A, "D: SELECT");
    is(3, RG_KEY_A | RG_KEY_B | RG_KEY_RIGHT, SNES_PAD_B | SNES_PAD_Y | SNES_PAD_RIGHT, "D: run and jump");
    is(3, 0, 0, "D: nothing");
    is(3, RG_KEY_MENU, 0, "D: MENU alone");
    is(3, RG_KEY_MENU | RG_KEY_START, SNES_PAD_SELECT, "D: MENU+START");
    is(3, RG_KEY_START, 0, "D: MENU let go first");
    is(3, 0, 0, "D: START let go"), is(3, RG_KEY_START, SNES_PAD_START, "D: START again");
    is(3, 0, 0, "D: nothing");
    is(3, RG_KEY_MENU | RG_KEY_SELECT, SNES_PAD_X, "D: MENU+SELECT"), is(3, 0, 0, "D: nothing");
    is(3, RG_KEY_MENU | RG_KEY_B | RG_KEY_LEFT, SNES_PAD_L | SNES_PAD_LEFT, "D: MENU+B and left"), is(3, 0, 0, "D: nothing");
    is(3, RG_KEY_MENU | RG_KEY_A, SNES_PAD_R, "D: MENU+A"), is(3, 0, 0, "D: nothing");
    is(0, RG_KEY_START, SNES_PAD_X, "A: START"), is(0, 0, 0, "A: nothing");
    is(0, RG_KEY_MENU | RG_KEY_START, SNES_PAD_START, "A: MENU+START"), is(0, 0, 0, "A: nothing");
    is(1, RG_KEY_START, SNES_PAD_A, "B: START"), is(1, 0, 0, "B: nothing");
    is(2, RG_KEY_START, SNES_PAD_START, "C: START");
    is(2, RG_KEY_MENU | RG_KEY_START, SNES_PAD_START, "C has no combinations");
    is(2, RG_KEY_MENU, 0, "C: the buttons it has not");
    // Every set reaches Start, and every set but C, which leaves four out, all twelve buttons
    for (int i = 0; i < KEYMAPS_COUNT; i++)
    {
        int all = 0;
        for (int k = 0; k < 16; k++)
            all |= KEYMAPS[i].keys[k].local_mask ? KEYMAPS[i].keys[k].snes_mask : 0;
        if (all != (i == 2 ? 0x1FF & ~SNES_PAD_Y : 0xFFF))
            printf("FAILED set %d reaches %03x\n", i, all), failed++;
    }
    printf(failed ? "%d FAILED\n" : "SNES buttons: all right\n", failed);
    return failed != 0;
}
