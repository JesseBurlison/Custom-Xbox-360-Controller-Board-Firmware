// Calibration and light settings, saved in flash. Call after pad_radio_start, which opens NVS.
#pragma once

#include "pad_axis.h"

void settings_load_cal(pad_cal_t *cal);   // falls back to pad_cal_default
void settings_save_cal(const pad_cal_t *cal);

typedef struct { uint8_t effect, level; } settings_look_t;   // see ring_look
void settings_load_look(settings_look_t *look);
void settings_save_look(const settings_look_t *look);
