#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "nvs_flash.h"

#include "bcm_config.h"

#include "luminosidade.h"
#include "velocidade_limpador.h"
#include "dimmer_interno.h"
#include "seta.h"
#include "farol.h"
#include "trava_portas.h"
#include "pisca_alerta.h"
#include "velocidade_veiculo.h"
#include "can_bcm.h"
#include "oled_display.h"
#include "leds.h"
#include "botao.h"
#include "encoder.h"
#include "adc_shared.h"
#include "bluetooth_serial.h"

static const char *TAG = "BCM";

/* ---------- Desenha o painel do display ---------- */
static void draw_dashboard(void)
{
    char line[24];

    oled_clear();

    /* Barra de título */
    oled_draw_fill_rect(0, 0, OLED_WIDTH, 10, 1);
    oled_draw_text(2, 1, "BCM - Body Control", 0);

    snprintf(line, sizeof(line), "Luz : %u%%", luminosidade_get_percent());
    oled_draw_text(0, 12, line, 1);

    snprintf(line, sizeof(line), "Limp: %u%%", velocidade_limpador_get_percent());
    oled_draw_text(0, 22, line, 1);

    snprintf(line, sizeof(line), "F:%s", farol_get_str());
    oled_draw_text(0, 32, line, 1);

    snprintf(line, sizeof(line), "P:%s", trava_get_str());
    oled_draw_text(0, 42, line, 1);

    /* Seta esquerda / direita / pisca */
    if (pisca_alerta_get())                 oled_draw_text(0, 52, "SETA << >> (HAZ)", 1);
    else if (seta_get_esquerda())           oled_draw_text(0, 52, "SETA  <<  ", 1);
    else if (seta_get_direita())            oled_draw_text(0, 52, "SETA  >>  ", 1);
    else                                    oled_draw_text(0, 52, "SETA  --  ", 1);

    /* Coluna direita: velocidade do veículo (0x100) e dimmer */
    uint8_t speed;
    bool speed_valid = velocidade_veiculo_get_valid(&speed);
    oled_draw_text(66, 12, BCM_CAN_SELF_TEST ? "CAN TEST" : (speed_valid ? "CAN ON" : "CAN --"), 1);
    if (speed_valid) snprintf(line, sizeof(line), "%3u km/h", (unsigned)speed);
    else snprintf(line, sizeof(line), "--- km/h");
    oled_draw_text(66, 22, line, 1);

    snprintf(line, sizeof(line), "Dim %3u%%", dimmer_get_percent());
    oled_draw_text(66, 32, line, 1);

    /* Indicador AutoLock */
    if (speed_valid && speed > BCM_AUTOLOCK_SPEED_KMH && trava_get())
        oled_draw_text(66, 42, "AUTOLOCK", 1);

    oled_update();
}

/* ---------- Aplica botões / encoder ao estado ---------- */
static void process_inputs(void)
{
    botao_update();
    encoder_update();

    if (botao_get_click_esq())   { seta_toggle_esquerda(); }
    if (botao_get_click_dir())   { seta_toggle_direita();  }
    if (botao_get_click_farol()) { farol_next();           }
    if (botao_get_click_trava()) { trava_toggle(); }

    enc_event_t ev = encoder_get_event();
    switch (ev) {
        case ENC_EVT_CW:    dimmer_inc(); break;
        case ENC_EVT_CCW:   dimmer_dec(); break;
        case ENC_EVT_CLICK: pisca_alerta_toggle(); break;
        default: break;
    }
}

/* ---------- Escolhe o modo visual da barra de LEDs ---------- */
static void update_leds_mode(void)
{
    if (pisca_alerta_get())             leds_set_mode(LED_MODE_PISCA_ALERTA);
    else if (seta_get_esquerda())       leds_set_mode(LED_MODE_SETA_ESQ);
    else if (seta_get_direita())        leds_set_mode(LED_MODE_SETA_DIR);
    else                                leds_set_mode(LED_MODE_DIMMER);

    leds_set_dimmer_raw(dimmer_get_raw());
}

/* ---------- Trava automática por velocidade (item 0x100) ---------- */
static void check_autolock(void)
{
    static bool ja_travou = false;
    uint8_t v;
    if (!velocidade_veiculo_get_valid(&v)) return;

    if (v > BCM_AUTOLOCK_SPEED_KMH && !trava_get() && !ja_travou) {
        trava_set(true);
        ja_travou = true;
        ESP_LOGW(TAG, "AUTOLOCK: velocidade=%u km/h -> portas travadas", v);
    }
    if (v <= 5) ja_travou = false;   /* rearma quando para */
}

/* ---------- Task principal ---------- */
static void bcm_task(void *arg)
{
    (void)arg;
    int64_t last_tx = 0;
    int64_t last_draw = 0;
    int64_t last_bt = -100;

    while (1) {
        process_inputs();
        seta_update();
        update_leds_mode();
        leds_update();
        check_autolock();

        int64_t now = esp_timer_get_time() / 1000;

        if (now - last_tx >= BCM_TX_PERIOD_MS) {
            last_tx = now;
            can_bcm_send_status();
        }
        if (now - last_bt >= 100) {
            last_bt = now;
            uint8_t speed = 0;
            bool valid = velocidade_veiculo_get_valid(&speed);
            bluetooth_serial_update_status(valid, speed, dimmer_get_percent(),
                luminosidade_get_percent(), velocidade_limpador_get_percent(),
                seta_get_esquerda(), seta_get_direita(), pisca_alerta_get(),
                trava_get(), (uint8_t)farol_get(), seta_get_blink_phase());
        }
        if (now - last_draw >= 200) {
            last_draw = now;
            draw_dashboard();
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

/* ---------- Entry point ---------- */
void app_main(void)
{
    ESP_LOGI(TAG, "==== BCM R8 CLUSTER COMPAT / MODO %d ====", BCM_RUN_MODE);
    /* Inicia CAN antes de OLED, Bluetooth e sensores. */
    velocidade_veiculo_init();
    esp_err_t can_ret = can_bcm_init();
    if (can_ret != ESP_OK) {
        ESP_LOGE(TAG, "CAN indisponivel: %s", esp_err_to_name(can_ret));
    } else if (xTaskCreatePinnedToCore(can_bcm_rx_task, "can_priority_task", 4096, NULL, 7, NULL, 1) != pdPASS) {
        ESP_LOGE(TAG, "Task CAN nao criada");
    }
    if (BCM_RUN_MODE != 2) {
        ESP_LOGI(TAG, "BANCADA: OLED, Bluetooth, PWM e sensores nao inicializados. Dados TX (modo 1) artificiais.");
        return;
    }

    /* NVS */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(TAG, "R8: BCM completa (BCM1 PUSH + PWM)");

    /* Inicialização de módulos */
    ESP_ERROR_CHECK(adc_shared_init());          /* cria o ADC uma vez só */
    ESP_ERROR_CHECK(luminosidade_init());
    ESP_ERROR_CHECK(velocidade_limpador_init());

    leds_init();
    botao_init();
    encoder_init();

    seta_init();
    farol_init();
    trava_init();
    dimmer_init();
    pisca_alerta_init();
    /* Bluetooth Classic SPP: teste independente dos sensores e da CAN. */
    ret = bluetooth_serial_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Bluetooth Serial nao iniciou: %s", esp_err_to_name(ret));
        /* O BCM continua funcionando mesmo se o Bluetooth falhar. */
    }

    ESP_ERROR_CHECK(oled_init());

    /* Task principal do BCM */
    ESP_ERROR_CHECK(xTaskCreate(bcm_task, "bcm", 6144, NULL, 5, NULL) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);

    ESP_LOGI(TAG, "==== BCM pronto ====");
}
