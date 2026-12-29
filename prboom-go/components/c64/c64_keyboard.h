#pragma once
// On-screen C64 keyboard for a pad: drawn into the C64's own picture, in C64 colours and letters.
#include <cstdint>

// Keyboard matrix codes (row * 8 + column), as in the core
enum
{
    C64_DEL = 0, C64_RETURN = 1, C64_CRSR_LR = 2, C64_F7 = 3, C64_F1 = 4, C64_F3 = 5, C64_F5 = 6, C64_CRSR_UD = 7,
    C64_LSHIFT = 15, C64_HOME = 51, C64_CTRL = 58, C64_SPACE = 60, C64_CBM = 61, C64_STOP = 63,
    C64_RESTORE = 64, // not in the matrix, it pulls the NMI line
};

struct C64Keyboard
{
    bool open = false;
    bool at_top = false;
    int row = 2, col = 0;
    int latched = 0;       // bit 0 SHIFT, 1 C=, 2 CTRL: held for the next key
    int pressed = -1;      // key code held down now
    int hold = 0;          // frames it stays down at least, so that a short press is not lost

    // Once per frame while open. The directions repeat; fire holds the key under the cursor.
    // Returns true when RESTORE was pressed.
    bool update(bool up, bool down, bool left, bool right, bool fire, bool del);
    void set_keys(uint8_t *key_matrix, uint8_t *rev_matrix) const;
    // pixels: colour numbers, w x h visible area, char_rom: the C64's 4 KB character ROM
    void draw(uint8_t *pixels, int stride, int w, int h, const uint8_t *char_rom) const;

private:
    uint32_t last = 0;
    int repeat = 0;
};

void c64_set_key(uint8_t *key_matrix, uint8_t *rev_matrix, int code);

// One line of text on a black bar, in the C64's letters
void c64_draw_text(uint8_t *pixels, int stride, int w, int y, const char *text, const uint8_t *char_rom);
