// Turns raw 12-bit ADC counts into stick and trigger values.
#pragma once

#include <stdbool.h>
#include <stdint.h>

enum { PAD_AXIS_LX, PAD_AXIS_LY, PAD_AXIS_RX, PAD_AXIS_RY, PAD_AXIS_LT, PAD_AXIS_RT, PAD_AXIS_COUNT };

// min and max are the raw counts at each end of travel. For triggers, center
// is the released reading and max or min (whichever is further) is fully pulled.
typedef struct {
    uint16_t min, center, max;
} pad_axis_cal_t;

typedef struct {
    pad_axis_cal_t axis[PAD_AXIS_COUNT];
} pad_cal_t;

// Typical values, used until the controller has been calibrated.
extern const pad_cal_t pad_cal_default;

// One stick. deadzone_pm is radial and in thousandths (20 = 2%). Output is
// rescaled so it still starts at zero at the deadzone edge.
void pad_stick(uint16_t raw_x, uint16_t raw_y, const pad_axis_cal_t *cx, const pad_axis_cal_t *cy,
               bool invert_x, bool invert_y, int deadzone_pm, int16_t *out_x, int16_t *out_y);

uint8_t pad_trigger(uint16_t raw, const pad_axis_cal_t *c);

// Calibration: begin with the sticks at rest, feed samples while the player
// moves everything to its limits, then finish. `axes` is a bit mask of the axes
// that are fitted (bit PAD_AXIS_LX and so on); the rest of *out is untouched.
// Finish returns false, changing nothing, if any fitted axis barely moved.
typedef struct {
    uint32_t  center_sum[PAD_AXIS_COUNT];
    uint32_t  center_n;
    pad_cal_t cal;
} pad_calibrator_t;

void pad_cal_begin(pad_calibrator_t *c);
void pad_cal_center(pad_calibrator_t *c, const uint16_t raw[PAD_AXIS_COUNT]);
void pad_cal_range(pad_calibrator_t *c, const uint16_t raw[PAD_AXIS_COUNT]);
bool pad_cal_finish(const pad_calibrator_t *c, uint32_t axes, pad_cal_t *out);
