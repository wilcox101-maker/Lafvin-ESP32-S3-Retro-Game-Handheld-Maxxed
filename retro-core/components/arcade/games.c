// Every game the arcade component knows.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
#include "arcade.h"

extern const arc_game_t arc_pacman, arc_puckman, arc_mspacman, arc_mspacmab;
extern const arc_game_t arc_pacplus, arc_crush, arc_eyes, arc_mrtnt, arc_lizwiz, arc_ponpoko, arc_dremshpr, arc_vanvan;
extern const arc_game_t arc_galaga, arc_galagao, arc_galagamw, arc_digdug, arc_digdug1, arc_digdugat;
extern const arc_game_t arc_frogger, arc_froggers1, arc_froggers2;
extern const arc_game_t arc_scramble, arc_theend, arc_scobra, arc_armorcar, arc_moonwar, arc_rescue, arc_minefld, arc_superbon, arc_tazmania, arc_losttomb, arc_anteater, arc_turtles, arc_amidar;
extern const arc_game_t arc_galaxian, arc_mooncrst, arc_jumpbug;
extern const arc_game_t arc_1942, arc_1942a, arc_1942b;
extern const arc_game_t arc_pbaction;
extern const arc_game_t arc_dkong, arc_dkongo, arc_dkongj, arc_dkongjr;
extern const arc_game_t arc_rallyx, arc_nrallyx, arc_jungler, arc_locomotn, arc_tactcian, arc_commsega;
extern const arc_game_t arc_higemaru, arc_vulgus, arc_exedexes, arc_savgbees, arc_jrpacman, arc_jrpacmanf, arc_ckong;
extern const arc_game_t arc_xevious;
extern const arc_game_t arc_bombjack, arc_bombjack2;
extern const arc_game_t arc_timeplt, arc_timepltc, arc_timeplta, arc_pooyan, arc_pooyans, arc_pootan;
extern const arc_game_t arc_mrdo, arc_mrdot, arc_ladybug, arc_pengo, arc_pengoj, arc_invaders, arc_phoenix;

const arc_game_t *const arc_game_list[] = {
    &arc_pacman, &arc_puckman, &arc_mspacman, &arc_mspacmab,
    &arc_pacplus, &arc_crush, &arc_eyes, &arc_mrtnt, &arc_lizwiz, &arc_ponpoko, &arc_dremshpr, &arc_vanvan,
    &arc_galaga, &arc_galagao, &arc_galagamw, &arc_digdug, &arc_digdug1, &arc_digdugat,
    &arc_frogger, &arc_froggers1, &arc_froggers2,
    &arc_scramble, &arc_theend, &arc_scobra, &arc_armorcar, &arc_moonwar, &arc_rescue, &arc_minefld, &arc_superbon, &arc_tazmania, &arc_losttomb, &arc_anteater, &arc_turtles, &arc_amidar,
    &arc_galaxian, &arc_mooncrst, &arc_jumpbug,
    &arc_1942, &arc_1942a, &arc_1942b,
    &arc_pbaction,
    &arc_dkong, &arc_dkongo, &arc_dkongj, &arc_dkongjr,
    &arc_rallyx, &arc_nrallyx, &arc_jungler, &arc_locomotn, &arc_tactcian, &arc_commsega, &arc_higemaru, &arc_vulgus, &arc_exedexes, &arc_savgbees, &arc_jrpacman, &arc_jrpacmanf, &arc_ckong,
    &arc_xevious, &arc_bombjack, &arc_bombjack2,
    &arc_timeplt, &arc_timepltc, &arc_timeplta, &arc_pooyan, &arc_pooyans, &arc_pootan,
    &arc_mrdo, &arc_mrdot, &arc_ladybug, &arc_pengo, &arc_pengoj, &arc_invaders, &arc_phoenix, NULL,
};
