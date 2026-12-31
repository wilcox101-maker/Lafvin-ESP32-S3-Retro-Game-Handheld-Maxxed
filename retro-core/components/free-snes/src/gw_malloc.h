// snes-retro-go-sd takes memory from four pools of its own chip. Here they are all the normal heap, cleared.
#pragma once
#include <stdlib.h>
#define dtc_malloc(size) calloc(1, size)
#define ahb_malloc(size) calloc(1, size)
#define ram_malloc(size) calloc(1, size)
#define itc_malloc(size) calloc(1, size)
#define dtc_calloc calloc
#define ahb_calloc calloc
#define ram_calloc calloc
#define itc_calloc calloc
