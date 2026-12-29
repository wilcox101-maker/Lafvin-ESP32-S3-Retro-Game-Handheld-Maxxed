// Every game the arcade component knows.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include "arcade.h"

extern const arc_game_t arc_pacman, arc_puckman, arc_mspacman, arc_mspacmab;
extern const arc_game_t arc_galaga, arc_galagao, arc_galagamw, arc_digdug, arc_digdug1, arc_digdugat;

const arc_game_t *const arc_game_list[] = {
    &arc_pacman, &arc_puckman, &arc_mspacman, &arc_mspacmab,
    &arc_galaga, &arc_galagao, &arc_galagamw, &arc_digdug, &arc_digdug1, &arc_digdugat, NULL,
};
