#include "link.h"

#include "board.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pad_radio.h"

static const char *TAG = "link";

#define SEARCH_DWELL_MS  15     // per channel; the dongle answers a probe at once
#define PAIR_DWELL_MS    40
#define PAIR_TIMEOUT_MS  30000
#define FEEDBACK_LOST_MS 500    // the dongle sends feedback every 20 ms
#define CONFIRM_MS       5000   // for a newly paired dongle to answer

static link_status_t  status;
static uint8_t        peer[6];
static pad_feedback_t feedback;
static uint16_t       seq;
static int            ch_index;
static uint32_t       ch_since, pair_since, heard_at, sent_ms;
static bool           unconfirmed;    // new pairing, not saved until the dongle answers
static uint32_t       paired_at;

static void go(link_status_t s)
{
    static const char *const names[] = {"unpaired", "searching", "pairing", "up"};
    if (s != status) ESP_LOGI(TAG, "%s", names[s]);
    status = s;
    if (s != LINK_UP) feedback = (pad_feedback_t){0};
}

static void next_channel(uint32_t now, uint32_t dwell)
{
    if (now - ch_since < dwell || pad_radio_busy()) return;
    ch_index = (ch_index + 1) % PAD_CHANNEL_COUNT;
    pad_radio_set_channel(pad_channels[ch_index]);
    ch_since = now;
    sent_ms = now - TX_PERIOD_MS * 4;   // probe the new channel right away
}

void link_start(void)
{
    pad_radio_start();
    if (pad_radio_load_peer(peer)) {
        pad_radio_set_peer(peer);
        go(LINK_SEARCHING);
    } else {
        ESP_LOGW(TAG, "not paired yet: hold SYNC for 2 seconds");
    }
}

void link_start_pairing(uint32_t now)
{
    pair_since = ch_since = now;
    unconfirmed = false;
    go(LINK_PAIRING);
}

// Goes back to the saved dongle, if there is one.
static void stop_pairing(void)
{
    unconfirmed = false;
    bool known = pad_radio_load_peer(peer);
    pad_radio_set_peer(known ? peer : NULL);
    go(known ? LINK_SEARCHING : LINK_UNPAIRED);
}

static void handle(const pad_rx_t *rx, uint32_t now)
{
    if (rx->type == PAD_PKT_PAIR_ACK && status == LINK_PAIRING) {
        ESP_LOGI(TAG, "dongle found: %02x:%02x:%02x:%02x:%02x:%02x", rx->src[0], rx->src[1], rx->src[2],
                 rx->src[3], rx->src[4], rx->src[5]);
        pad_radio_set_peer(rx->src);
        unconfirmed = true;
        paired_at = now;
        pad_radio_set_channel(rx->pair.channel);
        ch_since = now;
        go(LINK_SEARCHING);   // the first probe confirms the pairing to the dongle
    } else if (rx->type == PAD_PKT_FEEDBACK && pad_radio_is_peer(rx->src) &&
               (status == LINK_UP || status == LINK_SEARCHING)) {
        heard_at = now;
        if (unconfirmed) {
            unconfirmed = false;
            pad_radio_save_peer(rx->src);
            ESP_LOGI(TAG, "pairing saved");
        }
        pad_read_feedback(&rx->feedback, &feedback);
        if (rx->feedback.channel != pad_radio_channel()) pad_radio_set_channel(rx->feedback.channel);
        go(LINK_UP);
    }
}

link_status_t link_tick(const pad_state_t *s, uint8_t battery_pct, uint32_t now)
{
    pad_rx_t rx;
    while (pad_radio_recv(&rx, 0)) handle(&rx, now);

    switch (status) {
    case LINK_UNPAIRED:
        break;

    case LINK_PAIRING:
        if (now - pair_since >= PAIR_TIMEOUT_MS) {
            stop_pairing();
            break;
        }
        next_channel(now, PAIR_DWELL_MS);
        if (now - sent_ms >= 10) {
            pad_pkt_pair_t p = pad_make_pair(PAD_PKT_PAIR_REQ, pad_radio_channel());
            if (pad_radio_broadcast(&p, sizeof p)) sent_ms = now;
        }
        break;

    case LINK_SEARCHING:
    case LINK_UP: {
        if (status == LINK_UP && now - heard_at >= FEEDBACK_LOST_MS) {
            ch_since = now;   // try the current channel again first
            go(LINK_SEARCHING);
        }
        if (unconfirmed && now - paired_at >= CONFIRM_MS) {
            stop_pairing();
            break;
        }
        bool searching = status == LINK_SEARCHING;
        if (searching) next_channel(now, SEARCH_DWELL_MS);
        if (now - sent_ms >= (searching ? TX_PERIOD_MS * 2 : TX_PERIOD_MS)) {
            pad_pkt_state_t p = pad_make_state(s, seq, searching ? PAD_FLAG_PROBE : 0, battery_pct);
            if (pad_radio_send(&p, sizeof p)) {
                seq++;
                sent_ms = now;
            }
        }
        break;
    }
    }
    return status;
}

pad_feedback_t link_feedback(void) { return feedback; }

void link_goodbye(void)
{
    if (status == LINK_UNPAIRED) return;
    // After a dropout the dongle may still be showing our pad, on any channel.
    const bool lost = status != LINK_UP;
    if (status == LINK_PAIRING) stop_pairing();
    const pad_state_t neutral = {0};
    for (int sent = 0, tries = 0; sent < 3 && tries < 20; tries++) {
        if (lost && !pad_radio_busy()) pad_radio_set_channel(pad_channels[sent]);
        pad_pkt_state_t p = pad_make_state(&neutral, seq, PAD_FLAG_BYE, PAD_BATTERY_UNKNOWN);
        if (pad_radio_send(&p, sizeof p)) {
            seq++;
            sent++;
        }
        vTaskDelay(pdMS_TO_TICKS(4));
    }
    if (status == LINK_UP) go(LINK_SEARCHING);
}

void link_resume(void)
{
    pad_rx_t rx;
    while (pad_radio_recv(&rx, 0)) {}
}
