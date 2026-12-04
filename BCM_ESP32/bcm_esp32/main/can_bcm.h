#ifndef CAN_BCM_H
#define CAN_BCM_H

#include <stdint.h>
#include "esp_err.h"

/* BCM_Status 0x200, DLC 8, BCM_Top_Avan_R5.dbc:
 * Byte 0: bit0 trava, bit1 pisca-alerta, bits2..3 farol,
 *         bit4 seta direita, bit6 seta esquerda; bits5/7 reservados.
 * Byte 1: luminosidade; byte 2: dimmer; byte 3: limpador.
 * Bytes 4..7: reservados, zero. Percentuais unsigned, fator 0.3922.
 */
esp_err_t can_bcm_init(void);
/* Chamar apenas da task BCM. ESP_OK indica atualizacao da mailbox, nao ACK. */
esp_err_t can_bcm_send_status(void);

/* Task proprietaria do driver CAN (criada com xTaskCreate no bcm_esp32.c) */
void can_bcm_rx_task(void *arg);

#endif