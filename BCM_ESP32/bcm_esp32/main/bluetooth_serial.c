#include <stdint.h>
#include "sdkconfig.h"

#if !CONFIG_BT_ENABLED || !CONFIG_BT_BLUEDROID_ENABLED || !CONFIG_BT_CLASSIC_ENABLED || !CONFIG_BT_SPP_ENABLED || !CONFIG_BTDM_CTRL_MODE_BR_EDR_ONLY
#error "BCM SPP: habilite Bluetooth Classic, Bluedroid, SPP e BR/EDR Only (sdkconfig.defaults)."
#endif
#include <string.h>
#include <stdio.h>
#include "bluetooth_serial.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_bt_api.h"
#include "esp_spp_api.h"

#define SPP_DEVICE_NAME       "BCM_ESP32"
#define SPP_SERVICE_NAME      "BCM_ESP32"
#define SPP_RX_MAX_LEN        256
#define SPP_QUEUE_LENGTH      8
#define SPP_TASK_STACK_SIZE   4096
#define SPP_TASK_PRIORITY     5

static const char *TAG = "BT_SPP";

typedef enum {
    BT_MSG_CONNECTED = 0,
    BT_MSG_DATA
} bt_msg_type_t;

typedef struct {
    bt_msg_type_t type;
    uint32_t handle;
    uint16_t len;
    uint8_t data[SPP_RX_MAX_LEN];
} bt_msg_t;

static QueueHandle_t s_bt_queue = NULL;

/* Dados de monitoramento somente leitura. A task BCM publica um snapshot
 * consistente; a task Bluetooth envia periodicamente (sem alterar atuadores). */
typedef struct {
    bool valid, left, right, hazard, locked, phase;
    uint8_t speed, internal, ambient, wiper, headlight;
} bcm_snapshot_t;
static portMUX_TYPE s_snapshot_lock = portMUX_INITIALIZER_UNLOCKED;
static bcm_snapshot_t s_snapshot;
static bool s_snapshot_ready = false;
static uint32_t s_monitor_handle = 0;
static bool s_monitor_open = false, s_monitor_busy = false, s_monitor_congested = false;
/* Contadores compartilhados entre callback e task, protegidos pelo mesmo lock. */
static uint32_t s_queries, s_accepted, s_written, s_errors, s_dropped;
static int64_t s_pending_since;
/* Apenas a task SPP grava este buffer. Nao reutilizar enquanto WRITE_EVT pendente. */
static char s_tx_line[96];

void bluetooth_serial_update_status(bool can_valid, uint8_t speed, uint8_t internal,
    uint8_t ambient, uint8_t wiper, bool left, bool right, bool hazard,
    bool locked, uint8_t headlight, bool phase)
{
    bcm_snapshot_t next = { .valid=can_valid, .speed=speed, .internal=internal,
        .ambient=ambient, .wiper=wiper, .left=left, .right=right,
        .hazard=hazard, .locked=locked, .headlight=headlight, .phase=phase };
    portENTER_CRITICAL(&s_snapshot_lock);
    s_snapshot = next;
    s_snapshot_ready = true;
    portEXIT_CRITICAL(&s_snapshot_lock);
}

static void spp_send_status(uint32_t handle)
{
    bcm_snapshot_t st;
    int64_t now = esp_timer_get_time();
    portENTER_CRITICAL(&s_snapshot_lock);
    st = s_snapshot;
    bool ready = s_snapshot_ready && s_monitor_open && s_monitor_handle == handle &&
        !s_monitor_busy && !s_monitor_congested;
    if (ready) { s_monitor_busy = true; s_pending_since = now; }
    portEXIT_CRITICAL(&s_snapshot_lock);
    if (!ready) return;
    /* CAN invalida nao impede o envio dos sensores locais. */
    int n = snprintf(s_tx_line, sizeof(s_tx_line), "BCM1,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\r\n",
        (unsigned)st.valid, (unsigned)(st.valid ? st.speed : 0), (unsigned)st.internal,
        (unsigned)st.ambient, (unsigned)st.wiper, (unsigned)st.left,
        (unsigned)st.right, (unsigned)st.hazard, (unsigned)st.locked,
        (unsigned)st.headlight, (unsigned)st.phase);
    esp_err_t ret = ESP_ERR_INVALID_SIZE;
    if (n > 0 && n < (int)sizeof(s_tx_line))
        ret = esp_spp_write(handle, n, (uint8_t *)s_tx_line);
    portENTER_CRITICAL(&s_snapshot_lock);
    if (s_monitor_open && s_monitor_handle == handle) {
        if (ret == ESP_OK) ++s_accepted;
        else { s_monitor_busy = false; ++s_errors; }
    }
    portEXIT_CRITICAL(&s_snapshot_lock);
    if (ret != ESP_OK) ESP_LOGW(TAG, "Telemetria SPP: %s", esp_err_to_name(ret));
}

static void bt_spp_task(void *arg);
static void bt_spp_callback(esp_spp_cb_event_t event, esp_spp_cb_param_t *param);

/*
 * A callback do Bluetooth apenas copia os dados para uma fila.
 * O processamento e o envio da resposta ficam em uma task separada.
 */
static void bt_spp_callback(esp_spp_cb_event_t event, esp_spp_cb_param_t *param)
{
    if (param == NULL) {
        return;
    }

    switch (event) {
    case ESP_SPP_INIT_EVT:
        if (param->init.status == ESP_SPP_SUCCESS) {
            ESP_LOGI(TAG, "Servico SPP inicializado");

            esp_err_t ret = esp_bt_gap_set_scan_mode(
                ESP_BT_CONNECTABLE,
                ESP_BT_GENERAL_DISCOVERABLE
            );
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "Falha ao habilitar descoberta Bluetooth: %s",
                         esp_err_to_name(ret));
                break;
            }

            ret = esp_spp_start_srv(
                ESP_SPP_SEC_NONE,
                ESP_SPP_ROLE_SLAVE,
                0,
                SPP_SERVICE_NAME
            );
            if (ret != ESP_OK) {
                ESP_LOGE(TAG, "Falha ao iniciar servidor SPP: %s",
                         esp_err_to_name(ret));
            }
        } else {
            ESP_LOGE(TAG, "Falha ao inicializar o servico SPP");
        }
        break;

    case ESP_SPP_START_EVT:
        if (param->start.status == ESP_SPP_SUCCESS) {
            ESP_LOGI(TAG, "Servidor Bluetooth SPP pronto. Nome: %s", SPP_DEVICE_NAME);
            ESP_LOGI(TAG, "Procure por %s no celular e conecte usando um terminal SPP",
                     SPP_DEVICE_NAME);
        } else {
            ESP_LOGE(TAG, "O servidor SPP nao conseguiu iniciar");
        }
        break;

    case ESP_SPP_SRV_OPEN_EVT:
        if (param->srv_open.status == ESP_SPP_SUCCESS) {
            bt_msg_t message = {0};
            message.type = BT_MSG_CONNECTED;
            message.handle = param->srv_open.handle;
            portENTER_CRITICAL(&s_snapshot_lock);
            s_monitor_handle = message.handle;
            s_monitor_open = true;
            s_monitor_busy = false;
            s_monitor_congested = false;
            s_queries = s_accepted = s_written = s_errors = s_dropped = 0;
            s_pending_since = 0;
            portEXIT_CRITICAL(&s_snapshot_lock);

            ESP_LOGI(TAG, "Celular conectado via Bluetooth Classic SPP");

            if (xQueueSend(s_bt_queue, &message, 0) != pdTRUE) {
                ESP_LOGW(TAG, "Fila Bluetooth cheia; primeira resposta sera por consulta");
            }
        } else {
            ESP_LOGW(TAG, "Tentativa de conexao SPP falhou");
        }
        break;

    case ESP_SPP_DATA_IND_EVT: {
        if (param->data_ind.len == 0 || param->data_ind.data == NULL) {
            break;
        }

        bt_msg_t message = {0};
        message.type = BT_MSG_DATA;
        message.handle = param->data_ind.handle;
        message.len = param->data_ind.len;

        if (message.len > SPP_RX_MAX_LEN) {
            message.len = SPP_RX_MAX_LEN;
            ESP_LOGW(TAG, "Mensagem maior que %u bytes; trecho excedente descartado",
                     (unsigned)SPP_RX_MAX_LEN);
        }

        memcpy(message.data, param->data_ind.data, message.len);

        if (xQueueSend(s_bt_queue, &message, 0) != pdTRUE) {
            portENTER_CRITICAL(&s_snapshot_lock);
            ++s_dropped;
            portEXIT_CRITICAL(&s_snapshot_lock);
        }
        break;
    }

    case ESP_SPP_WRITE_EVT:
        portENTER_CRITICAL(&s_snapshot_lock);
        if (s_monitor_open && s_monitor_handle == param->write.handle) {
            s_monitor_busy = false;
            s_monitor_congested = param->write.cong;
            if (param->write.status == ESP_SPP_SUCCESS) ++s_written;
            else ++s_errors;
        }
        portEXIT_CRITICAL(&s_snapshot_lock);
        break;

    case ESP_SPP_CONG_EVT:
        portENTER_CRITICAL(&s_snapshot_lock);
        if (s_monitor_open && s_monitor_handle == param->cong.handle)
            s_monitor_congested = param->cong.cong;
        portEXIT_CRITICAL(&s_snapshot_lock);
        break;

    case ESP_SPP_CLOSE_EVT:
        portENTER_CRITICAL(&s_snapshot_lock);
        if (s_monitor_handle == param->close.handle) {
            s_monitor_open = false;
            s_monitor_busy = false;
            s_monitor_congested = false;
        }
        portEXIT_CRITICAL(&s_snapshot_lock);
        ESP_LOGI(TAG, "Conexao Bluetooth SPP encerrada");
        break;

    default:
        break;
    }
}

static void bt_spp_task(void *arg)
{
    (void)arg;
    bt_msg_t message;
    int64_t last_report = esp_timer_get_time();
    int64_t last_push = -100000;
    while (1) {
        if (xQueueReceive(s_bt_queue, &message, pdMS_TO_TICKS(20)) == pdTRUE) {
            if (message.type == BT_MSG_CONNECTED) {
                /* Sem banner/echo: todos os envios passam pelo controle WRITE_EVT. */
                /* Envio centralizado abaixo; clientes antigos podem continuar consultando. */
            } else if (message.type == BT_MSG_DATA && memchr(message.data, '?', message.len)) {
                portENTER_CRITICAL(&s_snapshot_lock);
                if (s_monitor_open && s_monitor_handle == message.handle) ++s_queries;
                portEXIT_CRITICAL(&s_snapshot_lock);
                /* Envio centralizado abaixo; clientes antigos podem continuar consultando. */
            }
        }
        int64_t now = esp_timer_get_time();
        if (now - last_push >= 100000) {
            last_push = now;
            portENTER_CRITICAL(&s_snapshot_lock);
            uint32_t handle = s_monitor_handle;
            bool connected = s_monitor_open;
            portEXIT_CRITICAL(&s_snapshot_lock);
            if (connected) spp_send_status(handle);
        }
        if (now - last_report >= 2000000) {
            last_report = now;
            portENTER_CRITICAL(&s_snapshot_lock);
            bool open = s_monitor_open, busy = s_monitor_busy, cong = s_monitor_congested;
            bool ready = s_snapshot_ready, can = s_snapshot.valid;
            unsigned speed = s_snapshot.speed;
            uint32_t queries = s_queries, accepted = s_accepted, written = s_written;
            uint32_t errors = s_errors, dropped = s_dropped;
            int64_t pending_ms = busy ? (now - s_pending_since) / 1000 : 0;
            portEXIT_CRITICAL(&s_snapshot_lock);
            if (open) ESP_LOGI(TAG, "BCM1 Q=%lu TX=%lu DONE=%lu ERR=%lu DROP=%lu busy=%d cong=%d ready=%d CAN=%d V=%u pending_ms=%lld",
                (unsigned long)queries, (unsigned long)accepted, (unsigned long)written,
                (unsigned long)errors, (unsigned long)dropped, (int)busy, (int)cong,
                (int)ready, (int)can, can ? speed : 0, (long long)pending_ms);
        }
    }
}

esp_err_t bluetooth_serial_init(void)
{
    if (s_bt_queue != NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    s_bt_queue = xQueueCreate(SPP_QUEUE_LENGTH, sizeof(bt_msg_t));
    if (s_bt_queue == NULL) {
        ESP_LOGE(TAG, "Nao foi possivel criar a fila Bluetooth");
        return ESP_ERR_NO_MEM;
    }

    if (xTaskCreate(bt_spp_task,
                    "bt_spp_task",
                    SPP_TASK_STACK_SIZE,
                    NULL,
                    SPP_TASK_PRIORITY,
                    NULL) != pdPASS) {
        ESP_LOGE(TAG, "Nao foi possivel criar a task Bluetooth");
        vQueueDelete(s_bt_queue);
        s_bt_queue = NULL;
        return ESP_ERR_NO_MEM;
    }

    /* Inicializa o controlador Bluetooth Classic. */
    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    esp_err_t ret = esp_bt_controller_init(&bt_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_bt_controller_init falhou: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = esp_bt_controller_enable(ESP_BT_MODE_CLASSIC_BT);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_bt_controller_enable falhou: %s", esp_err_to_name(ret));
        return ret;
    }

    /* Inicializa a pilha Bluedroid, necessaria para Bluetooth Classic SPP. */
    ret = esp_bluedroid_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_bluedroid_init falhou: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = esp_bluedroid_enable();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_bluedroid_enable falhou: %s", esp_err_to_name(ret));
        return ret;
    }

    /* ESP-IDF 6.x utiliza esp_bt_gap_set_device_name(). */
    ret = esp_bt_gap_set_device_name(SPP_DEVICE_NAME);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Nao foi possivel definir o nome Bluetooth: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ret = esp_spp_register_callback(bt_spp_callback);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_spp_register_callback falhou: %s", esp_err_to_name(ret));
        return ret;
    }

    /* ESP-IDF 6.x utiliza esp_spp_enhanced_init() no lugar de esp_spp_init(). */
    esp_spp_cfg_t spp_cfg = {
    .mode = ESP_SPP_MODE_CB,
    .enable_l2cap_ertm = true,
    };

    ret = esp_spp_enhanced_init(&spp_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_spp_enhanced_init falhou: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "Inicializacao do Bluetooth Classic solicitada");
    return ESP_OK;
}
