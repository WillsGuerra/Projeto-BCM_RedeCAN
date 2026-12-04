#include "can_bcm.h"
#include "bcm_can_payload.h"
#include "pcm_decode.h"
#include "bcm_config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/twai.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "luminosidade.h"
#include "velocidade_limpador.h"
#include "dimmer_interno.h"
#include "seta.h"
#include "trava_portas.h"
#include "farol.h"
#include "pisca_alerta.h"
#include "velocidade_veiculo.h"

static const char *TAG = "CAN_BCM";
/* Mailbox de valor mais recente. O driver legado copia twai_message_t. */
static QueueHandle_t s_latest;

esp_err_t can_bcm_init(void)
{
    if (s_latest) return ESP_ERR_INVALID_STATE;
    /* Mesmo conjunto de macros e filas padrao do Cluster funcional. */
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(
        CAN_TX_GPIO, CAN_RX_GPIO, TWAI_MODE_NORMAL);
    const twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
    const twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    g.alerts_enabled = TWAI_ALERT_TX_SUCCESS | TWAI_ALERT_TX_FAILED |
        TWAI_ALERT_BUS_ERROR | TWAI_ALERT_ERR_PASS | TWAI_ALERT_BUS_OFF |
        TWAI_ALERT_BUS_RECOVERED | TWAI_ALERT_RX_QUEUE_FULL;
    s_latest = xQueueCreate(1, sizeof(twai_message_t));
    if (!s_latest) return ESP_ERR_NO_MEM;
    esp_err_t err = twai_driver_install(&g, &t, &f);
    if (err == ESP_OK) {
        err = twai_start();
        if (err != ESP_OK) (void)twai_driver_uninstall();
    }
    if (err != ESP_OK) {
        vQueueDelete(s_latest); s_latest = NULL;
        ESP_LOGE(TAG, "TWAI init: %s", esp_err_to_name(err));
        return err;
    }
    ESP_LOGI(TAG, "R8 TWAI NORMAL 500 kbps TX=%d RX=%d modo=%d PCM_SPEED_BYTE=%d",
        CAN_TX_GPIO, CAN_RX_GPIO, BCM_RUN_MODE, BCM_PCM_SPEED_BYTE);
    ESP_LOGI(TAG, "Timing: TSEG1=%u TSEG2=%u SJW=%u SP=%.2f%%; filas TX=%lu RX=%lu",
        (unsigned)t.tseg_1, (unsigned)t.tseg_2, (unsigned)t.sjw,
        100.0 * (1u+t.tseg_1)/(1u+t.tseg_1+t.tseg_2),
        (unsigned long)g.tx_queue_len, (unsigned long)g.rx_queue_len);
    return ESP_OK;
}

/* Somente a task BCM consulta os getters dos componentes. */
esp_err_t can_bcm_send_status(void)
{
    if (!s_latest) return ESP_ERR_INVALID_STATE;
    if (BCM_RUN_MODE != 2) return ESP_OK;
    twai_message_t msg = {0};
    msg.identifier = CAN_ID_BCM_STATUS;
    msg.data_length_code = 8;
    msg.ss = 0; /* modo normal, como Cluster */
    bcm_can_pack_status(msg.data, trava_get(), pisca_alerta_get(),
        (uint8_t)farol_get(), seta_get_direita(), seta_get_esquerda(),
        luminosidade_get_raw(), dimmer_get_raw(), velocidade_limpador_get_raw());
    return xQueueOverwrite(s_latest, &msg) == pdPASS ? ESP_OK : ESP_FAIL;
}

/* Unica task que chama o driver apos a inicializacao. */
void can_bcm_rx_task(void *arg)
{
    (void)arg;
    uint32_t rx = 0, tx_ok = 0, tx_failed = 0, tx_skipped = 0;
    uint32_t rx_other = 0, rx_invalid = 0;
    int last_speed = -1;
    int64_t last_report = esp_timer_get_time();
    int64_t last_recovery = -1000000;
    int64_t last_test_tx = esp_timer_get_time();
    for (;;) {
        twai_message_t msg;
        /* RX bloqueante como no PCM, com limite de drenagem para preservar TX. */
        for (unsigned i = 0; i < 16 && twai_receive(&msg, i == 0 ? pdMS_TO_TICKS(10) : 0) == ESP_OK; ++i) {
            uint8_t speed;
            if (bcm_pcm_decode(msg.identifier, msg.extd, msg.rtr, msg.data_length_code,
                               msg.data, BCM_PCM_SPEED_BYTE, &speed)) {
                ++rx;
                velocidade_veiculo_set(speed);
                if (BCM_RUN_MODE != 2 || last_speed != speed || rx <= 3) {
                    last_speed = speed;
                    ESP_LOGI(TAG, "%sRX 0x100: %u km/h (B%d; data=%02X %02X %02X %02X %02X %02X %02X %02X)",
                        BCM_CAN_SELF_TEST ? "SELF-TEST " : "", (unsigned)speed, BCM_PCM_SPEED_BYTE,
                        (unsigned)msg.data[0], (unsigned)msg.data[1], (unsigned)msg.data[2], (unsigned)msg.data[3],
                        (unsigned)msg.data[4], (unsigned)msg.data[5], (unsigned)msg.data[6], (unsigned)msg.data[7]);
                }
            } else if (msg.extd || msg.rtr || msg.data_length_code > 8 || msg.identifier == CAN_ID_VEHICLE_SPEED) {
                ++rx_invalid;
                if (rx_invalid <= 10) ESP_LOGW(TAG, "RX rejeitado ID=0x%03lX DLC=%u ext=%u RTR=%u", (unsigned long)msg.identifier, (unsigned)msg.data_length_code, (unsigned)msg.extd, (unsigned)msg.rtr);
            } else {
                ++rx_other;
                if (rx_other <= 3) ESP_LOGI(TAG, "RX outro ID=0x%03lX DLC=%u", (unsigned long)msg.identifier, (unsigned)msg.data_length_code);
            }
        }
        uint32_t alerts = 0;
        if (twai_read_alerts(&alerts, 0) == ESP_OK) {
            if (alerts & TWAI_ALERT_TX_SUCCESS) ++tx_ok;
            if (alerts & TWAI_ALERT_TX_FAILED) ++tx_failed;
            if (alerts & TWAI_ALERT_BUS_OFF) ESP_LOGW(TAG, "BUS-OFF: verificar bitrate, ACK e conexoes");
            if (alerts & TWAI_ALERT_BUS_RECOVERED) ESP_LOGI(TAG, "BUS recuperado");
            if (alerts & TWAI_ALERT_RX_QUEUE_FULL) ESP_LOGW(TAG, "Fila RX cheia");
        }
        int64_t now = esp_timer_get_time();
        twai_status_info_t st = {0};
        if (twai_get_status_info(&st) == ESP_OK) {
            if (st.state == TWAI_STATE_BUS_OFF && BCM_RUN_MODE == 2 && now - last_recovery >= 1000000) {
                last_recovery = now;
                esp_err_t e = twai_initiate_recovery();
                ESP_LOGW(TAG, "Recuperacao: %s", esp_err_to_name(e));
            } else if (st.state == TWAI_STATE_STOPPED && BCM_RUN_MODE == 2) {
                esp_err_t e = twai_start();
                if (e != ESP_OK && now - last_report >= 1000000)
                    ESP_LOGW(TAG, "Restart: %s", esp_err_to_name(e));
            } else if (st.state == TWAI_STATE_RUNNING && st.msgs_to_tx == 0) {
                if (BCM_RUN_MODE == 1 && now - last_test_tx >= BCM_TX_PERIOD_MS * 1000LL) {
                    last_test_tx = now;
                    twai_message_t test = {0};
                    test.identifier = CAN_ID_BCM_STATUS;
                    test.data_length_code = 8;
                    test.ss = 1; /* diagnostico: sem retransmissoes automaticas */
                    bcm_can_pack_status(test.data, true, false, 2, false, true, 166, 179, 115);
                    if (twai_transmit(&test, pdMS_TO_TICKS(20)) != ESP_OK) ++tx_skipped;
                } else if (BCM_RUN_MODE == 2 && xQueueReceive(s_latest, &msg, 0) == pdTRUE) {
                    if (twai_transmit(&msg, pdMS_TO_TICKS(20)) != ESP_OK) ++tx_skipped;
                }
            }
            if (now - last_report >= 1000000) {
                last_report = now;
                ESP_LOGI(TAG, "state=%d RX100=%lu TX_OK=%lu TX_FAIL=%lu skip=%lu TEC=%lu REC=%lu BUS_ERR=%lu RX_DROP=%lu OTHER=%lu INVALID=%lu",
                    (int)st.state, (unsigned long)rx, (unsigned long)tx_ok,
                    (unsigned long)tx_failed, (unsigned long)tx_skipped,
                    (unsigned long)st.tx_error_counter, (unsigned long)st.rx_error_counter,
                    (unsigned long)st.bus_error_count, (unsigned long)st.rx_missed_count,
                    (unsigned long)rx_other, (unsigned long)rx_invalid);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1) ? pdMS_TO_TICKS(1) : 1);
    }
}
