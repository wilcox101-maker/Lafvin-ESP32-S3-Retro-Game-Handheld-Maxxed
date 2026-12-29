// Included ahead of every OpenTyrian source file (see CMakeLists.txt).
// Doom and Tyrian share one app, so the global names both use are given a prefix here.
#pragma once
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

// The engine calls exit() when it is done or a file is missing; here that leads back to the launcher
void tyr_exit(int code) __attribute__((noreturn));
#define exit tyr_exit
#define atexit(func) ((void)0)
#define main tyr_engine_main

// Shown on the title screen: the engine's release and the upstream commit it was taken from
#define OPENTYRIAN_VERSION "v2.1 26e40a2"

#include "tyr_names.h"
