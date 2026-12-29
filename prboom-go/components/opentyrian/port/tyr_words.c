// The game's data files tell the player which keyboard keys to press ("Press ESC to exit."). The kit
// has none, so those words are changed to its buttons as the texts are read.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0-or-later.
#include <string.h>
#include "SDL.h"

static const struct { const char *from, *to; } words[] = { // longer ones before the ones they contain
    {"pressing the \"enter\" key or the space bar", "pressing A"},
    {"press the Enter key or spacebar", "press A"},
    {"press Enter or hit the spacebar", "press A"},
    {"press Enter or the spacebar", "press A"},
    {"press Enter", "press A"},
    {"Press ENTER", "Press A"},
    {"keyboard command ~change fire~ or a joystick button assigned to ~Change rear weapon~", "~B~ button"},
    {"  Use Alt-X for a quick way to quit the game.", "  MENU leads back to the launcher."},
    {"  (Shortcut is ALT-L)", ""},
    {"  (Shortcut is ALT-S)", ""},
    {"up/down arrow keys", "up/down buttons"},
    {"right and left arrow keys", "right and left buttons"},
    {"left and right arrow keys", "left and right buttons"},
    {"eft/right arrow keys", "eft/right buttons"}, // with either L
    {"Use arrow keys", "Use the D-pad"},
    {"arrow keys", "D-pad"},
    {"Press a key", "Press a button"},
    {"done or ESC", "Done or B"},
    {"Press ESC", "Press B"},
};

void tyr_kit_words(char *text, size_t size)
{
    for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); i++)
    {
        const size_t from = strlen(words[i].from), to = strlen(words[i].to);
        char *at = strstr(text, words[i].from);
        if (at && strlen(text) - from + to < size)
        {
            memmove(at + to, at + from, strlen(at + from) + 1);
            memcpy(at, words[i].to, to);
        }
    }
}
