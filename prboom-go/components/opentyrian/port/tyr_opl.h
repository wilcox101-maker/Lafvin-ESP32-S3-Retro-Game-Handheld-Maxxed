#pragma once
#include <stdint.h>
void tyr_opl_init(int sample_rate);
void tyr_opl_write(unsigned reg, uint8_t value);
void tyr_opl_update(int16_t *samples, int count);
