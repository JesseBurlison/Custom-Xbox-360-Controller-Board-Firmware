#include "pad_axis.h"

#include <math.h>
#include <string.h>

#define ADC_MAX          4095
#define MIN_STICK_TRAVEL 400   // counts each side of center
#define MIN_TRIG_TRAVEL  300
#define EDGE_PM          20    // trim 2% off each end so full travel always reaches 100%
#define TRIG_REST_PM     30    // ignore the first 3% of trigger travel

// TMR sticks only swing from about 26% to 74% of the supply, so these start
// narrower than the ADC's range.
const pad_cal_t pad_cal_default = {
    .axis = {
        [PAD_AXIS_LX] = {1065, 2048, 3030}, [PAD_AXIS_LY] = {1065, 2048, 3030},
        [PAD_AXIS_RX] = {1065, 2048, 3030}, [PAD_AXIS_RY] = {1065, 2048, 3030},
        [PAD_AXIS_LT] = {300, 300, 3795},   [PAD_AXIS_RT] = {300, 300, 3795},
    },
};

// -1..1, before the deadzone
static float normalize(uint16_t raw, const pad_axis_cal_t *c, bool invert)
{
    float d = (float)raw - c->center;
    float span = d >= 0 ? (float)c->max - c->center : (float)c->center - c->min;
    span *= 1.0f - EDGE_PM / 1000.0f;
    if (span < 1) return 0;
    float v = d / span;
    if (v > 1) v = 1;
    if (v < -1) v = -1;
    return invert ? -v : v;
}

static int16_t to_i16(float v)
{
    if (v > 1) v = 1;
    if (v < -1) v = -1;
    return (int16_t)lroundf(v * (v < 0 ? 32768.0f : 32767.0f));
}

void pad_stick(uint16_t raw_x, uint16_t raw_y, const pad_axis_cal_t *cx, const pad_axis_cal_t *cy,
               bool invert_x, bool invert_y, int deadzone_pm, int16_t *out_x, int16_t *out_y)
{
    float x = normalize(raw_x, cx, invert_x);
    float y = normalize(raw_y, cy, invert_y);
    float dz = deadzone_pm / 1000.0f;
    float mag = sqrtf(x * x + y * y);
    if (mag <= dz || mag == 0) {
        *out_x = *out_y = 0;
        return;
    }
    float scale = (mag - dz) / (1 - dz) / mag;
    // Past the unit circle (the corners) leave the value alone; to_i16 clamps.
    if (mag > 1) scale = 1;
    *out_x = to_i16(x * scale);
    *out_y = to_i16(y * scale);
}

uint8_t pad_trigger(uint16_t raw, const pad_axis_cal_t *c)
{
    // The sensor may read higher or lower when pulled, so follow the longer side.
    int up = (int)c->max - c->center, down = (int)c->center - c->min;
    float travel = up >= down ? (float)raw - c->center : (float)c->center - raw;
    float span = (float)(up >= down ? up : down);
    float rest = span * TRIG_REST_PM / 1000.0f;
    float full = span * (1.0f - EDGE_PM / 1000.0f);
    if (full - rest < 1 || travel <= rest) return 0;
    float v = (travel - rest) / (full - rest);
    return v >= 1 ? 255 : (uint8_t)lroundf(v * 255);
}

void pad_cal_begin(pad_calibrator_t *c)
{
    memset(c, 0, sizeof *c);
    for (int i = 0; i < PAD_AXIS_COUNT; i++) c->cal.axis[i].min = ADC_MAX;
}

void pad_cal_center(pad_calibrator_t *c, const uint16_t raw[PAD_AXIS_COUNT])
{
    c->center_n++;
    for (int i = 0; i < PAD_AXIS_COUNT; i++) {
        c->center_sum[i] += raw[i];
        c->cal.axis[i].center = (uint16_t)(c->center_sum[i] / c->center_n);
    }
    pad_cal_range(c, raw);
}

void pad_cal_range(pad_calibrator_t *c, const uint16_t raw[PAD_AXIS_COUNT])
{
    for (int i = 0; i < PAD_AXIS_COUNT; i++) {
        pad_axis_cal_t *a = &c->cal.axis[i];
        if (raw[i] < a->min) a->min = raw[i];
        if (raw[i] > a->max) a->max = raw[i];
    }
}

bool pad_cal_finish(const pad_calibrator_t *c, uint32_t axes, pad_cal_t *out)
{
    if (c->center_n == 0) return false;
    for (int i = 0; i < PAD_AXIS_COUNT; i++) {
        if (!(axes & (1u << i))) continue;
        const pad_axis_cal_t *a = &c->cal.axis[i];
        int up = a->max - a->center, down = a->center - a->min;
        if (i >= PAD_AXIS_LT) {
            if (up < MIN_TRIG_TRAVEL && down < MIN_TRIG_TRAVEL) return false;
        } else if (up < MIN_STICK_TRAVEL || down < MIN_STICK_TRAVEL) {
            return false;
        }
    }
    for (int i = 0; i < PAD_AXIS_COUNT; i++) {
        if (axes & (1u << i)) out->axis[i] = c->cal.axis[i];
    }
    return true;
}
