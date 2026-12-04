#include "botao.h"
#include "bcm_config.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_err.h"
#include "esp_log.h"
#include <stdint.h>

/* Botões ativos em nível alto: solto=0, pressionado=1. */
#define DEBOUNCE_MS 30

typedef struct {
    gpio_num_t pin;
    int raw;
    int stable;
    int64_t changed_ms;
    bool click;
} btn_t;

static btn_t b_esq   = { .pin = BTN_SETA_ESQ_GPIO };
static btn_t b_dir   = { .pin = BTN_SETA_DIR_GPIO };
static btn_t b_farol = { .pin = BTN_FAROL_GPIO };
static btn_t b_trava = { .pin = BTN_TRAVA_GPIO };

static void init_btn(btn_t *b)
{
    b->raw = b->stable = gpio_get_level(b->pin);
    b->changed_ms = esp_timer_get_time() / 1000;
    b->click = false;
}

void botao_init(void)
{
    gpio_config_t io = {
        .pin_bit_mask = (1ULL<<BTN_SETA_ESQ_GPIO)|(1ULL<<BTN_SETA_DIR_GPIO)|
                        (1ULL<<BTN_FAROL_GPIO)|(1ULL<<BTN_TRAVA_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io));
    init_btn(&b_esq);
    init_btn(&b_dir);
    init_btn(&b_farol);
    init_btn(&b_trava);
    ESP_LOGI("BOTAO", "Pull-down ativo: GPIO %d=%d %d=%d %d=%d %d=%d",
             (int)b_esq.pin, b_esq.stable, (int)b_dir.pin, b_dir.stable,
             (int)b_farol.pin, b_farol.stable, (int)b_trava.pin, b_trava.stable);
}

static void update_btn(btn_t *b)
{
    int v = gpio_get_level(b->pin);
    int64_t now = esp_timer_get_time() / 1000;
    if (v != b->raw) {
        b->raw = v;
        b->changed_ms = now;
    }
    if (b->raw != b->stable && now - b->changed_ms >= DEBOUNCE_MS) {
        b->stable = b->raw;
        if (b->stable == 1) {
            b->click = true;
            ESP_LOGI("BOTAO", "GPIO %d pressionado", (int)b->pin);
        }
    }
}

void botao_update(void)
{
    update_btn(&b_esq);
    update_btn(&b_dir);
    update_btn(&b_farol);
    update_btn(&b_trava);
}

static bool consume(btn_t *b) { bool v = b->click; b->click = false; return v; }

bool botao_get_click_esq(void)   { return consume(&b_esq); }
bool botao_get_click_dir(void)   { return consume(&b_dir); }
bool botao_get_click_farol(void) { return consume(&b_farol); }
bool botao_get_click_trava(void) { return consume(&b_trava); }
