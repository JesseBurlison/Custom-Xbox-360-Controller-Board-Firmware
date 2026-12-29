#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "pad_axis.h"
#include "pad_proto.h"

typedef struct {
    pad_state_t pad;
    bool        sync;                    // the pairing button isn't part of the pad
    uint16_t    raw[PAD_AXIS_COUNT];     // for calibration
} inputs_t;

void    inputs_start(void);
void    inputs_read(const pad_cal_t *cal, uint32_t now_ms, inputs_t *out);
uint8_t inputs_battery_pct(void);        // PAD_BATTERY_UNKNOWN if not fitted
bool    inputs_on_usb_power(void);
