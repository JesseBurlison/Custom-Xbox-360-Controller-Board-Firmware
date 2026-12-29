// Controller side of the wireless link: finding the dongle, pairing, sending.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "pad_proto.h"

typedef enum { LINK_UNPAIRED, LINK_SEARCHING, LINK_PAIRING, LINK_UP } link_status_t;

void          link_start(void);        // starts the radio and loads the saved pairing
void          link_start_pairing(uint32_t now_ms);
// Call every millisecond.
link_status_t link_tick(const pad_state_t *s, uint8_t battery_pct, uint32_t now_ms);
// Latest rumble and LEDs from the PC. All zero when the link is down.
pad_feedback_t link_feedback(void);
// Tells the dongle we're leaving, so the PC doesn't see a frozen pad. Takes
// about 20 ms. The next link_tick searches again.
void          link_goodbye(void);
