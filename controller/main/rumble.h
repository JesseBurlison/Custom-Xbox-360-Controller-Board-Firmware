#pragma once

#include <stdint.h>

void rumble_start(void);
// max_pct caps the average motor voltage as a share of the supply.
void rumble_set(uint8_t big, uint8_t small, int max_pct);
