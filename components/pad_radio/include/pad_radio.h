// ESP-NOW link to one paired device. Used by both ends.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "pad_proto.h"

typedef struct {
    uint8_t src[6];
    int8_t  rssi;
    uint8_t type;               // pad_pkt_type_t, already checked
    union {
        pad_pkt_state_t    state;
        pad_pkt_feedback_t feedback;
        pad_pkt_pair_t     pair;
        uint8_t            raw[PAD_PKT_MAX];
    };
} pad_rx_t;

// Starts NVS, Wi-Fi and ESP-NOW. Call once.
void pad_radio_start(void);

// Scans for access points and returns the quietest of pad_channels. Takes a
// second or two, and must not run while a link is in use.
uint8_t pad_radio_quietest_channel(void);

void    pad_radio_set_channel(uint8_t channel);
uint8_t pad_radio_channel(void);

// The peer survives a reboot once saved.
bool pad_radio_load_peer(uint8_t mac[6]);
void pad_radio_save_peer(const uint8_t mac[6]);

// Chooses who pad_radio_send talks to. NULL means nobody.
void pad_radio_set_peer(const uint8_t *mac);
bool pad_radio_is_peer(const uint8_t mac[6]);

// Both return false without sending if the previous packet is still in the air,
// so old data never queues up. Try again on the next tick with newer data.
bool pad_radio_send(const void *pkt, size_t len);
bool pad_radio_broadcast(const void *pkt, size_t len);
bool pad_radio_busy(void);

bool pad_radio_recv(pad_rx_t *out, TickType_t wait);
