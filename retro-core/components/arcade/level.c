// How loud each game comes out, so that going from one to the next does not need the volume buttons.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// The boards keep MAME's levels, and those are far apart: from -30 LUFS (Minefield) to -12.5 (Xevious). As ReplayGain
// does for music, each game gets one fixed gain towards one loudness, measured as EBU R 128 lays down, and no more than
// its peaks leave room for. The figures come from tools/tests/arcade/loudness.py.
#include <math.h>
#include <string.h>
#include "arcade.h"

static const struct
{
    char set[9];
    int8_t db;
} levels[] = { // A game that is not here takes its parent's; without one it stays as it is
    {"mspacman", 3}, {"crush", -4}, {"mrtnt", 1}, {"lizwiz", -3}, {"dremshpr", 1}, {"vanvan", 9}, {"galaga", -1},
    {"digdug", -5}, {"frogger", 9}, {"scramble", 1}, {"theend", 1}, {"scobra", 1}, {"armorcar", 4}, {"moonwar", -1},
    {"rescue", 7}, {"minefld", 11}, {"superbon", -2}, {"losttomb", -2}, {"anteater", -6}, {"turtles", 1},
    {"amidar", 9}, {"galaxian", -1}, {"mooncrst", -5}, {"jumpbug", -1}, {"1942", 1}, {"pbaction", 7}, {"dkongjr", 4},
    {"nrallyx", -6}, {"jungler", 2}, {"locomotn", -1}, {"commsega", 1}, {"higemaru", 9}, {"vulgus", 7},
    {"exedexes", 7}, {"jrpacman", 3}, {"xevious", -6}, {"bombjack", 4}, {"pooyan", 2}, {"mrdo", 6}, {"ladybug", 10},
    {"pengo", -2},
};

int arc_level(const arc_game_t *game)
{
    for (; game; game = game->parent ? arc_find(game->parent) : NULL)
        for (size_t i = 0; i < sizeof(levels) / sizeof(levels[0]); i++)
            if (!strcmp(levels[i].set, game->set))
                return levels[i].db;
    return 0;
}

void arc_audio(int16_t *out, int count)
{
    static const arc_game_t *game;
    static int gain; // 256: as it is
    if (game != arc.game)
        game = arc.game, gain = lrintf(256 * powf(10, arc_level(game) / 20.f));
    arc.game->board->audio(out, count);
    if (gain == 256)
        return;
    for (int i = 0; i < count; i++)
    {
        int v = out[i] * gain >> 8;
        out[i] = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
    }
}
