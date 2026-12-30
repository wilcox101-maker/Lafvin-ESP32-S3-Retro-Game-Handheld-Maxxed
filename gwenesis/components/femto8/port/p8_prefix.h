// Compiled in front of every femto8 file.
// Copyright (C) 2026 wilcox101-maker. Licence: MIT, as femto8's own (../LICENSE).
#pragma once
#include <rg_system.h>
// The lowest address Lua may use of the task's stack: calls nested deeper end in an error message
extern uintptr_t p8_stack_limit;
// Where dset() and cstore() write. The cart itself is never written to.
#define CARTDATA_PATH RG_BASE_PATH_SAVES "/pico8/cdata"
#define DEFAULT_CARTS_PATH RG_BASE_PATH_SAVES "/pico8/carts"
