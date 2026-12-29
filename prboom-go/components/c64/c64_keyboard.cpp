#include "c64_keyboard.h"

#include <cstring>

struct Key
{
    const char *label; // up to three characters
    int code;
};

static const int COLS = 13, ROWS = 5, CELL_W = 24, CELL_H = 14;

static const Key keys[ROWS][COLS] = {
    {{"F1", C64_F1}, {"F3", C64_F3}, {"F5", C64_F5}, {"F7", C64_F7}, {"STP", C64_STOP}, {"RST", C64_RESTORE}, {"CTL", C64_CTRL},
     {"C=", C64_CBM}, {"SHF", C64_LSHIFT}, {"HOM", C64_HOME}, {"<-", 57}, {"^", 54}, {"DEL", C64_DEL}},
    {{"1", 56}, {"2", 59}, {"3", 8}, {"4", 11}, {"5", 16}, {"6", 19}, {"7", 24}, {"8", 27}, {"9", 32}, {"0", 35}, {"+", 40}, {"-", 43}, {"#", 48}},
    {{"Q", 62}, {"W", 9}, {"E", 14}, {"R", 17}, {"T", 22}, {"Y", 25}, {"U", 30}, {"I", 33}, {"O", 38}, {"P", 41}, {"@", 46}, {"*", 49}, {"RET", C64_RETURN}},
    {{"A", 10}, {"S", 13}, {"D", 18}, {"F", 21}, {"G", 26}, {"H", 29}, {"J", 34}, {"K", 37}, {"L", 42}, {":", 45}, {";", 50}, {"=", 53}, {"RET", C64_RETURN}},
    {{"Z", 12}, {"X", 23}, {"C", 20}, {"V", 31}, {"B", 28}, {"N", 39}, {"M", 36}, {",", 47}, {".", 44}, {"/", 55}, {"SPC", C64_SPACE}, {"C-R", C64_CRSR_LR}, {"C-D", C64_CRSR_UD}},
};

void c64_set_key(uint8_t *key_matrix, uint8_t *rev_matrix, int code)
{
    if (code < 0 || code > 63)
        return;
    key_matrix[code >> 3] &= ~(1 << (code & 7));
    rev_matrix[code & 7] &= ~(1 << (code >> 3));
}

static int latch_bit(int code)
{
    return code == C64_LSHIFT ? 1 : code == C64_CBM ? 2 : code == C64_CTRL ? 4 : 0;
}

bool C64Keyboard::update(bool up, bool down, bool left, bool right, bool fire, bool del)
{
    const uint32_t now = up | down << 1 | left << 2 | right << 3 | fire << 4 | del << 5;
    const uint32_t fresh = now & ~last;
    uint32_t move = fresh & 15;
    bool restore = false;

    if ((now & 15) && (now & 15) == (last & 15))
    {
        if (++repeat >= 14) // then every 4 frames
            move = now & 15, repeat -= 4;
    }
    else
        repeat = 0;
    last = now;

    if (hold > 0)
        --hold;
    const bool still_down = (now & 0x30) != 0;
    if (pressed >= 0 && hold == 0 && !still_down)
    {
        pressed = -1;
        latched = 0;
    }

    if (pressed < 0) // the cursor stands still while a key is down
    {
        if (move & 1) row = (row + ROWS - 1) % ROWS;
        if (move & 2) row = (row + 1) % ROWS;
        if (move & 4) col = (col + COLS - 1) % COLS;
        if (move & 8) col = (col + 1) % COLS;
    }
    if (fresh & 0x30)
    {
        const int code = (fresh & 0x20) ? C64_DEL : keys[row][col].code;
        if (code == C64_RESTORE)
            restore = true;
        else if (latch_bit(code))
            latched ^= latch_bit(code);
        else
            pressed = code, hold = 3;
    }
    return restore;
}

void C64Keyboard::set_keys(uint8_t *key_matrix, uint8_t *rev_matrix) const
{
    // The latched keys alone count too: some games ask for SHIFT or C= by itself
    if (latched & 1) c64_set_key(key_matrix, rev_matrix, C64_LSHIFT);
    if (latched & 2) c64_set_key(key_matrix, rev_matrix, C64_CBM);
    if (latched & 4) c64_set_key(key_matrix, rev_matrix, C64_CTRL);
    c64_set_key(key_matrix, rev_matrix, pressed);
}

static uint8_t screen_code(char c)
{
    if (c == '#') return 0x1c; // pound sign
    if (c == '^') return 0x1e; // arrow up
    if (c >= '@' && c <= 'Z') return c - '@';
    return c;
}

void C64Keyboard::draw(uint8_t *pixels, int stride, int w, int h, const uint8_t *char_rom) const
{
    const int left = (w - COLS * CELL_W) / 2, top = at_top ? 2 : h - ROWS * CELL_H - 2;

    for (int r = 0; r < ROWS; ++r)
    {
        for (int c = 0; c < COLS; ++c)
        {
            const Key &key = keys[r][c];
            const bool here = r == row && c == col;
            const bool on = (latched & latch_bit(key.code)) || (pressed >= 0 && pressed == key.code);
            const uint8_t back = on ? 5 : here ? 7 : (r == 0 ? 11 : 0);     // green, yellow, dark grey, black
            const uint8_t front = (on || here) ? 0 : 1;
            uint8_t *cell = pixels + (top + r * CELL_H) * stride + left + c * CELL_W;

            for (int y = 0; y < CELL_H; ++y)
            {
                memset(cell + y * stride, 12, CELL_W);
                if (y < CELL_H - 1)
                    memset(cell + y * stride, back, CELL_W - 1);
            }
            const int len = strlen(key.label);
            const int shift = len == 3 ? 7 : 8; // three letters are set a little closer
            const int x0 = (CELL_W - 1 - len * shift) / 2;
            for (int i = 0; i < len; ++i)
            {
                // "<-" is the arrow-left key: one sign
                if (key.code == 57 && i == 1)
                    break;
                const uint8_t *glyph = char_rom + (key.code == 57 ? 0x1f : screen_code(key.label[i])) * 8;
                for (int y = 0; y < 8; ++y)
                    for (int x = 0; x < 8; ++x)
                        if (glyph[y] & (0x80 >> x))
                        {
                            const int px = (key.code == 57 ? 8 : x0 + i * shift) + x;
                            if (px >= 0 && px < CELL_W - 1)
                                cell[(y + 3) * stride + px] = front;
                        }
            }
        }
    }
}

void c64_draw_text(uint8_t *pixels, int stride, int w, int y, const char *text, const uint8_t *char_rom)
{
    int len = strlen(text);
    if (len > w / 8)
        len = w / 8;
    const int left = (w - len * 8) / 2;
    for (int row = 0; row < 10; ++row)
        memset(pixels + (y + row) * stride, 0, w);
    for (int i = 0; i < len; ++i)
    {
        char c = text[i];
        if (c >= 'a' && c <= 'z')
            c -= 32;
        if (c < ' ' || c > 'Z')
            c = ' ';
        const uint8_t *glyph = char_rom + screen_code(c) * 8;
        for (int row = 0; row < 8; ++row)
            for (int x = 0; x < 8; ++x)
                if (glyph[row] & (0x80 >> x))
                    pixels[(y + 1 + row) * stride + left + i * 8 + x] = 1;
    }
}
