#ifndef BCM_CAN_PAYLOAD_H
#define BCM_CAN_PAYLOAD_H
#include <stdint.h>
#include <stdbool.h>

/* BCM_Top_Avan_R5.dbc: Intel, unsigned; byte 0 bits 5,7 reserved. */
static inline void bcm_can_pack_status(uint8_t data[8], bool locked,
    bool hazard, uint8_t headlight, bool right, bool left,
    uint8_t ambient, uint8_t internal, uint8_t wiper)
{
    data[0] = (uint8_t)((locked ? 1u : 0u) |
        (hazard ? 2u : 0u) | ((headlight & 3u) << 2) |
        (right ? 0x10u : 0u) | (left ? 0x40u : 0u));
    data[1] = ambient;
    data[2] = internal;
    data[3] = wiper;
    data[4] = data[5] = data[6] = data[7] = 0;
}
#endif
