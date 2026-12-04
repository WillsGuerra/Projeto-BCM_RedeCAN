#include "leds.h"
#include "bcm_config.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "seta.h"

/* Oito canais de PWM hardware, todos controlados pela task BCM. */
static const int s_pins[LED_BAR_QTY] = {
    LED_BAR_GPIO_0, LED_BAR_GPIO_1, LED_BAR_GPIO_2, LED_BAR_GPIO_3,
    LED_BAR_GPIO_4, LED_BAR_GPIO_5, LED_BAR_GPIO_6, LED_BAR_GPIO_7
};
static const char *TAG = "LEDS";
static led_mode_t s_mode = LED_MODE_OFF;
static uint8_t s_dimmer;
static bool s_ready, s_previous_phase;
static int64_t s_phase_start_ms;
static uint16_t s_applied[LED_BAR_QTY];

void leds_init(void)
{
    ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = BCM_LED_PWM_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    esp_err_t err = ledc_timer_config(&timer);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Timer PWM: %s", esp_err_to_name(err));
        return;
    }
    for (int i = 0; i < LED_BAR_QTY; ++i) {
        ledc_channel_config_t ch = {
            .gpio_num = s_pins[i], .speed_mode = LEDC_LOW_SPEED_MODE,
            .channel = (ledc_channel_t)i, .intr_type = LEDC_INTR_DISABLE,
            .timer_sel = LEDC_TIMER_0, .duty = 0, .hpoint = 0,
        };
        err = ledc_channel_config(&ch);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "PWM GPIO %d: %s", s_pins[i], esp_err_to_name(err));
            return;
        }
        s_applied[i] = 0;
    }
    s_ready = true;
    ESP_LOGI(TAG, "PWM LEDC: %d canais, %d Hz, 8 bits", LED_BAR_QTY, BCM_LED_PWM_FREQ_HZ);
}

void leds_set_mode(led_mode_t m)
{
    if (m != s_mode) {
        s_mode = m;
        s_previous_phase = false;
    }
}

void leds_set_dimmer_raw(uint8_t raw_0_255)
{
    s_dimmer = raw_0_255;
}

static void apply_duty(int i, uint16_t duty)
{
    if (s_applied[i] == duty) return;
    esp_err_t err = ledc_set_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)i, duty);
    if (err == ESP_OK) err = ledc_update_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)i);
    if (err == ESP_OK) s_applied[i] = duty;
    else ESP_LOGE(TAG, "PWM canal %d: %s", i, esp_err_to_name(err));
}

void leds_update(void)
{
    if (!s_ready) return;
    bool phase = seta_get_blink_phase();
    int64_t now = esp_timer_get_time() / 1000;
    if (phase && !s_previous_phase) s_phase_start_ms = now;
    s_previous_phase = phase;
    /* Uma fase ON dura 500 ms: os 8 LEDs entram em passos de 60 ms. */
    int count = phase ? (int)((now - s_phase_start_ms) / 60) + 1 : 0;
    if (count > LED_BAR_QTY) count = LED_BAR_QTY;
    for (int i = 0; i < LED_BAR_QTY; ++i) {
        uint16_t duty = 0;
        switch (s_mode) {
        case LED_MODE_DIMMER: duty = s_dimmer; break;
        case LED_MODE_SETA_ESQ: duty = i < count ? 255 : 0; break;
        case LED_MODE_SETA_DIR: duty = i >= LED_BAR_QTY - count ? 255 : 0; break;
        case LED_MODE_PISCA_ALERTA: duty = phase ? 255 : 0; break;
        case LED_MODE_OFF: default: break;
        }
        apply_duty(i, duty);
    }
}
