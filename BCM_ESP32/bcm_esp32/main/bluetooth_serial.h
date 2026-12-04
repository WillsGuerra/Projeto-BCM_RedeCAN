#ifndef BLUETOOTH_SERIAL_H
#define BLUETOOTH_SERIAL_H

#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

/**
 * Inicializa o Bluetooth Classic usando SPP (Serial Port Profile).
 * O ESP32 atua como servidor e aguarda a conexao do celular.
 */
esp_err_t bluetooth_serial_init(void);

/* Snapshot read-only da BCM, atualizado pela task principal. */
void bluetooth_serial_update_status(bool can_valid, uint8_t speed, uint8_t internal,
    uint8_t ambient, uint8_t wiper, bool left, bool right, bool hazard,
    bool locked, uint8_t headlight, bool phase);

#endif /* BLUETOOTH_SERIAL_H */
