// Makes the ESP32-S3's native USB port look like a wired Xbox 360 controller.
#pragma once

#include <stdbool.h>

#include "pad_proto.h"

// Called from the USB task when the PC changes rumble or the player LEDs.
typedef void (*xinput_usb_feedback_cb_t)(const pad_feedback_t *f);

void xinput_usb_start(xinput_usb_feedback_cb_t on_feedback);

// True once the PC has set us up and isn't asleep.
bool xinput_usb_ready(void);

// Sends the state on the next USB poll. If called faster than the PC polls,
// only the newest state is sent. Does nothing while not ready.
void xinput_usb_send(const pad_state_t *s);

// Plugs in or unplugs, as far as the PC can tell, without touching the cable.
void xinput_usb_attach(bool attached);

bool xinput_usb_suspended(void);
void xinput_usb_wake_pc(void);
