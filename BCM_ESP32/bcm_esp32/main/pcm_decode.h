#ifndef PCM_DECODE_H
#define PCM_DECODE_H
#include <stdint.h>
#include <stdbool.h>
/* Frame PCM Standard, DATA, DLC 8. O layout deve ser escolhido explicitamente. */
static inline bool bcm_pcm_decode(uint32_t id, bool extd, bool rtr,
    uint8_t dlc, const uint8_t *data, unsigned speed_byte, uint8_t *speed)
{
    if (id != 0x100 || extd || rtr || dlc != 8 || !data || !speed ||
        (speed_byte != 0 && speed_byte != 2)) return false;
    *speed = data[speed_byte];
    return true;
}
#endif
