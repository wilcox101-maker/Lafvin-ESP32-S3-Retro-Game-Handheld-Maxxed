// Stands in for OpenTyrian's opl.h: see tyr_opl.c
#pragma once
#include "loudness.h"
#include "tyr_opl.h"
#define opl_init() tyr_opl_init(audioSampleRate)
#define opl_write(reg, val) tyr_opl_write(reg, val)
#define opl_update(buf, num) tyr_opl_update(buf, num)
