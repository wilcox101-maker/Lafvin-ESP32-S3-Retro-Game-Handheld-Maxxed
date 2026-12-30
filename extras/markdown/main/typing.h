// Two ways to type with ten buttons: six tiles that lie like the buttons, two presses for every letter; or a keyboard
// with a marker that is moved over it. MIT licence, see extras/LICENCE.txt.
#pragma once

#include <ui.h>

enum // what typing_next() returns besides a character
{
    TYPED_NOTHING = 0,      // the time is up
    TYPED_LOOK = 1000,      // only the tiles changed: draw again
    TYPED_BACK, TYPED_BACK_WORD, TYPED_TAKE, TYPED_MENU,
    TYPED_UP, TYPED_DOWN, TYPED_LEFT, TYPED_RIGHT, TYPED_WORD_LEFT, TYPED_LINE_END,
    TYPED_HEADING, TYPED_BOLD, TYPED_ITALIC, TYPED_TODO, TYPED_LIST, TYPED_MORE,
};

extern bool typing_grid;    // the keyboard instead of the tiles

void typing_reset(void);    // for a new note
void typing_begin(void);    // after a menu
int typing_next(int ms, bool capital); // capital: a sentence begins here
int typing_top(void);       // the text ends above this line
void typing_draw(bool capital);
