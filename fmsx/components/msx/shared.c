// The Z80 and the AY-3-8910 of the arcade tab, compiled for this app.
// Copyright (C) 2026 wilcox101-maker and contributors. Licence: GPL-2.0 (see COPYING in the repository root).
//
// The MSX makes its CPU wait one cycle at every fetch of an instruction byte (Handbook, chapter 1); the prefixes
// are fetches too.
#include <stdint.h>
#define Z80_BEGIN(c, op) \
    ((c)->r.cycles -= 1 + ((op) == 0xCB || (op) == 0xDD || (op) == 0xED || (op) == 0xFD))
#include "../../../retro-core/components/arcade/z80.c"
#undef A
#undef F
#undef B
#undef C
#undef D
#undef E
#undef H
#undef L
#undef T
#include "../../../retro-core/components/arcade/sound.c"
