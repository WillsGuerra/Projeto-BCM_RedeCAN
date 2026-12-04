#ifndef BCM_CONFIG_H
#define BCM_CONFIG_H

/* ================= I2C / OLED ================= */
#define BCM_I2C_PORT            I2C_NUM_0
#define BCM_I2C_SDA_GPIO        33
#define BCM_I2C_SCL_GPIO        32
#define BCM_I2C_FREQ_HZ         400000
#define OLED_I2C_ADDR           0x3C
#define OLED_WIDTH              128
#define OLED_HEIGHT             64

/* ================= Potenciômetros (ADC1) ================= */
#define POT_LUMINOSIDADE_ADC_CH ADC_CHANNEL_6   /* GPIO34 */
#define POT_LIMPADOR_ADC_CH     ADC_CHANNEL_7   /* GPIO35 */

/* ================= Barra de LEDs (8) ================= */
#define LED_BAR_QTY             8
#define BCM_LED_PWM_FREQ_HZ     1000
#define LED_BAR_GPIO_0          13
#define LED_BAR_GPIO_1          12
#define LED_BAR_GPIO_2          14
#define LED_BAR_GPIO_3          27
#define LED_BAR_GPIO_4          26
#define LED_BAR_GPIO_5          15
#define LED_BAR_GPIO_6          2
#define LED_BAR_GPIO_7          16

/* ================= Push-buttons (pull-down, ativos em 1) ================= */
#define BTN_SETA_ESQ_GPIO       23
#define BTN_SETA_DIR_GPIO       25
#define BTN_FAROL_GPIO          4  /* Botao 3: GPIO24 inexistente no ESP32; alternativa provisoria */
#define BTN_TRAVA_GPIO          5

/* ================= Encoder KY-040 ================= */
#define ENC_CLK_GPIO            17
#define ENC_DT_GPIO             18
#define ENC_SW_GPIO             19

/* ================= CAN (TJA1050) ================= */
#define CAN_TX_GPIO             21
#define CAN_RX_GPIO             22

/* R8: escolha um modo, sem alterar GPIOs ou IDs.
 * 0 = RX normal, somente CAN (ACK ativo; sem frames proprios).
 * 1 = TX de bancada, 0x200 fixo (dados artificiais, sem atuadores).
 * 2 = BCM completa, sensores, OLED, Bluetooth e TX 0x200 independente de RX.
 * Todos os modos: somente 0x100 e interpretado como velocidade.
 */
#define BCM_RUN_MODE            2
#define BCM_CAN_SELF_TEST       0
#define BCM_CAN_BITRATE         500000
/* 2 = PCM real / DBC R8; 0 = DBC original, somente simulacao antiga. */
#define BCM_PCM_SPEED_BYTE      2
#define BCM_SPEED_TIMEOUT_MS    1500
#if BCM_RUN_MODE < 0 || BCM_RUN_MODE > 2
#error "Modo R8 invalido"
#endif
#if BCM_PCM_SPEED_BYTE != 0 && BCM_PCM_SPEED_BYTE != 2
#error "Escolha byte 0 ou 2 de acordo com o DBC"
#endif

/* ================= IDs CAN ================= */
#define CAN_ID_BCM_STATUS       0x200   /* Tx BCM -> barramento  */
#define CAN_ID_VEHICLE_SPEED    0x100   /* Rx PCM -> barramento  */

/* ================= Parâmetros BCM ================= */
#define BCM_TX_PERIOD_MS        100
#define BCM_AUTOLOCK_SPEED_KMH  20

#endif /* BCM_CONFIG_H */
