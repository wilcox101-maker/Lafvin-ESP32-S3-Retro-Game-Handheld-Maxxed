// When the arcade and frame_skip.c leave out a picture. Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0.
#pragma once

#include <stdbool.h>

// The system's own frame skip knows only whole steps, and once it has gone from 0 to 1 it never returns to 0: on a kit
// five seconds at 97% speed cost Xevious half its pictures for the rest of the game. Here the work done is counted
// against the time there is, and one picture goes when the game is so far behind that the sound could run dry.
#define PACE_BEHIND     3500  // us. A frame's sound goes out in one piece and leaves about 6 ms spare (i2s.c)
#define PACE_MOST       20000 // us. Later than this the sound has stopped already, and that time is not owed any more
#define PACE_IN_A_ROW   5     // At least every sixth picture is drawn

typedef struct
{
    int behind;         // How far the game lags, in us
    int in_a_row;       // Pictures left out since the last one drawn
    int drawn, skipped; // In the current stretch of 60
    int level;          // Pictures left out for each one drawn in the last stretch, rounded: for the menu's top line
} pace_t;

// Call after every frame. work: us it took, without waiting for the sound. period: us it may take.
// Returns whether to leave out the next picture.
static inline bool pace_next(pace_t *p, int work, int period, bool drawn, bool display_busy)
{
    // The 64th part is for handing over the sound, which is not in `work`
    p->behind += work - (period - period / 64);
    if (p->behind < 0)
        p->behind = 0;
    if (p->behind > PACE_MOST)
        p->behind = PACE_MOST;

    if (drawn)
        p->drawn++, p->in_a_row = 0;
    else
        p->skipped++, p->in_a_row++;
    if (p->drawn + p->skipped >= 60)
    {
        p->level = p->drawn ? (p->skipped + p->drawn / 2) / p->drawn : PACE_IN_A_ROW;
        p->drawn = p->skipped = 0;
    }

    if (p->in_a_row >= PACE_IN_A_ROW)
        return false;
    return p->behind > PACE_BEHIND || (drawn && display_busy);
}
