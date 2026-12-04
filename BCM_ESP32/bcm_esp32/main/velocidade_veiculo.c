#include "velocidade_veiculo.h"
#include "bcm_config.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static uint8_t s_kmh;
static int64_t s_last_us = -1;

void velocidade_veiculo_init(void)
{
    portENTER_CRITICAL(&s_lock);
    s_kmh = 0; s_last_us = -1;
    portEXIT_CRITICAL(&s_lock);
}
void velocidade_veiculo_set(uint8_t v)
{
    int64_t now = esp_timer_get_time();
    portENTER_CRITICAL(&s_lock);
    s_kmh = v; s_last_us = now;
    portEXIT_CRITICAL(&s_lock);
}
bool velocidade_veiculo_get_valid(uint8_t *kmh)
{
    portENTER_CRITICAL(&s_lock);
    uint8_t v = s_kmh;
    int64_t last = s_last_us;
    portEXIT_CRITICAL(&s_lock);
    if (kmh) *kmh = v;
    return last >= 0 && esp_timer_get_time() - last <= BCM_SPEED_TIMEOUT_MS * 1000LL;
}
uint8_t velocidade_veiculo_get(void)
{
    uint8_t v;
    velocidade_veiculo_get_valid(&v);
    return v;
}
