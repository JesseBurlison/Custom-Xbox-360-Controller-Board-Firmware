#include "pad_radio.h"

#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_now.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/queue.h"
#include "nvs.h"
#include "nvs_flash.h"

static const char *TAG = "radio";

// 12 Mbps keeps a packet under about 0.1 ms on air. ESP-NOW's 1 Mbps default
// would need most of a millisecond.
#define LINK_RATE       WIFI_PHY_RATE_12M
#define TX_POWER        60       // quarter dBm, so 15 dBm
#define TX_STUCK_US     50000    // stop waiting for a lost send callback
#define SCAN_MAX_APS    40

static const uint8_t broadcast_mac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static QueueHandle_t rx_queue;
static uint8_t       peer_mac[6];
static bool          has_peer;
static uint8_t       current_channel;
static atomic_bool   in_flight;
static int64_t       sent_at;

static void on_sent(const esp_now_send_info_t *info, esp_now_send_status_t status)
{
    atomic_store(&in_flight, false);
}

// Runs in the Wi-Fi task, so only copy and leave.
static void on_recv(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    int type = len > 0 ? pad_pkt_check(data, (size_t)len) : 0;
    if (!type) return;
    pad_rx_t rx = {.rssi = info->rx_ctrl->rssi, .type = (uint8_t)type};
    memcpy(rx.src, info->src_addr, 6);
    memcpy(rx.raw, data, (size_t)len);
    xQueueSend(rx_queue, &rx, 0);
}

static void add_peer(const uint8_t *mac)
{
    esp_now_peer_info_t p = {.ifidx = WIFI_IF_STA, .channel = 0};   // 0 = current channel
    memcpy(p.peer_addr, mac, 6);
    ESP_ERROR_CHECK(esp_now_add_peer(&p));
}

void pad_radio_start(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    rx_queue = xQueueCreate(16, sizeof(pad_rx_t));
    configASSERT(rx_queue);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));   // keep listening between packets
    ESP_ERROR_CHECK(esp_wifi_set_max_tx_power(TX_POWER));

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(on_sent));
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_recv));
    add_peer(broadcast_mac);
    pad_radio_set_channel(pad_channels[0]);
}

uint8_t pad_radio_quietest_channel(void)
{
    uint8_t best = pad_channels[0];
    wifi_scan_config_t scan = {.show_hidden = true};
    uint16_t n = SCAN_MAX_APS;
    wifi_ap_record_t *aps = calloc(n, sizeof *aps);
    if (aps && esp_wifi_scan_start(&scan, true) == ESP_OK &&
        esp_wifi_scan_get_ap_records(&n, aps) == ESP_OK) {
        int best_score = INT32_MAX;
        for (int c = 0; c < PAD_CHANNEL_COUNT; c++) {
            int score = 0;
            for (int i = 0; i < n; i++) {
                // A 20 MHz network spills about two channels each way.
                int level = aps[i].rssi + 100;
                if (abs((int)aps[i].primary - pad_channels[c]) <= 3 && level > 0) score += level * level;
            }
            ESP_LOGI(TAG, "channel %d: congestion score %d", pad_channels[c], score);
            if (score < best_score) {
                best_score = score;
                best = pad_channels[c];
            }
        }
    } else {
        ESP_LOGW(TAG, "scan failed, using channel %d", best);
        esp_wifi_clear_ap_list();
    }
    free(aps);
    return best;
}

void pad_radio_set_channel(uint8_t channel)
{
    esp_err_t err = esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
    if (err == ESP_OK) current_channel = channel;
    else ESP_LOGW(TAG, "set channel %d: %s", channel, esp_err_to_name(err));
}

uint8_t pad_radio_channel(void) { return current_channel; }

bool pad_radio_load_peer(uint8_t mac[6])
{
    nvs_handle_t h;
    if (nvs_open("link", NVS_READONLY, &h) != ESP_OK) return false;
    size_t len = 6;
    bool ok = nvs_get_blob(h, "peer", mac, &len) == ESP_OK && len == 6;
    nvs_close(h);
    return ok;
}

void pad_radio_save_peer(const uint8_t mac[6])
{
    nvs_handle_t h;
    esp_err_t err = nvs_open("link", NVS_READWRITE, &h);
    if (err == ESP_OK) {
        err = nvs_set_blob(h, "peer", mac, 6);
        if (err == ESP_OK) err = nvs_commit(h);
        nvs_close(h);
    }
    if (err != ESP_OK) ESP_LOGE(TAG, "could not save pairing: %s", esp_err_to_name(err));
}

void pad_radio_set_peer(const uint8_t *mac)
{
    if (has_peer && mac && memcmp(peer_mac, mac, 6) == 0) return;
    if (has_peer) esp_now_del_peer(peer_mac);
    has_peer = mac != NULL;
    if (!mac) return;

    memcpy(peer_mac, mac, 6);
    add_peer(mac);
    esp_now_rate_config_t rate = {.phymode = WIFI_PHY_MODE_11G, .rate = LINK_RATE};
    esp_err_t err = esp_now_set_peer_rate_config(mac, &rate);
    if (err != ESP_OK) ESP_LOGW(TAG, "link stays at 1 Mbps: %s", esp_err_to_name(err));
}

bool pad_radio_is_peer(const uint8_t mac[6])
{
    return has_peer && memcmp(peer_mac, mac, 6) == 0;
}

bool pad_radio_busy(void)
{
    if (!atomic_load(&in_flight)) return false;
    if (esp_timer_get_time() - sent_at < TX_STUCK_US) return true;
    atomic_store(&in_flight, false);
    return false;
}

static bool send_to(const uint8_t *mac, const void *pkt, size_t len)
{
    if (pad_radio_busy()) return false;
    sent_at = esp_timer_get_time();
    atomic_store(&in_flight, true);
    if (esp_now_send(mac, pkt, len) == ESP_OK) return true;
    atomic_store(&in_flight, false);
    return false;
}

bool pad_radio_send(const void *pkt, size_t len)
{
    return has_peer && send_to(peer_mac, pkt, len);
}

bool pad_radio_broadcast(const void *pkt, size_t len)
{
    return send_to(broadcast_mac, pkt, len);
}

bool pad_radio_recv(pad_rx_t *out, TickType_t wait)
{
    return xQueueReceive(rx_queue, out, wait) == pdTRUE;
}
