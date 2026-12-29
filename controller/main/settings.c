#include "settings.h"

#include "esp_log.h"
#include "nvs.h"
#include "ring.h"

static const char *TAG = "settings";
#define KEY "cal_v1"   // rename if pad_cal_t changes

void settings_load_cal(pad_cal_t *cal)
{
    *cal = pad_cal_default;
    nvs_handle_t h;
    if (nvs_open("pad", NVS_READONLY, &h) == ESP_OK) {
        pad_cal_t saved;
        size_t len = sizeof saved;
        if (nvs_get_blob(h, KEY, &saved, &len) == ESP_OK && len == sizeof saved) {
            *cal = saved;
            nvs_close(h);
            return;
        }
        nvs_close(h);
    }
    ESP_LOGW(TAG, "not calibrated yet: hold BACK + START for 3 seconds");
}

void settings_save_cal(const pad_cal_t *cal)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open("pad", NVS_READWRITE, &h);
    if (err == ESP_OK) {
        err = nvs_set_blob(h, KEY, cal, sizeof *cal);
        if (err == ESP_OK) err = nvs_commit(h);
        nvs_close(h);
    }
    ESP_LOG_LEVEL(err == ESP_OK ? ESP_LOG_INFO : ESP_LOG_ERROR, TAG, "save calibration: %s", esp_err_to_name(err));
}

void settings_load_look(settings_look_t *look)
{
    *look = (settings_look_t){PAD_RING_RAINBOW, 2};
    nvs_handle_t h;
    if (nvs_open("pad", NVS_READONLY, &h) != ESP_OK) return;
    uint16_t v;
    if (nvs_get_u16(h, "look", &v) == ESP_OK && (v & 0xFF) < PAD_RING_COUNT && (v >> 8) < RING_LEVELS) {
        *look = (settings_look_t){(uint8_t)v, (uint8_t)(v >> 8)};
    }
    nvs_close(h);
}

void settings_save_look(const settings_look_t *look)
{
    nvs_handle_t h;
    if (nvs_open("pad", NVS_READWRITE, &h) != ESP_OK) return;
    esp_err_t err = nvs_set_u16(h, "look", (uint16_t)(look->effect | look->level << 8));
    if (err == ESP_OK) err = nvs_commit(h);
    if (err != ESP_OK) ESP_LOGE(TAG, "save light settings: %s", esp_err_to_name(err));
    nvs_close(h);
}
