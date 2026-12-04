#pragma once
#include <stdint.h>
typedef int esp_err_t; typedef int ledc_channel_t;
#define ESP_OK 0
#define LEDC_LOW_SPEED_MODE 0
#define LEDC_TIMER_8_BIT 8
#define LEDC_TIMER_0 0
#define LEDC_AUTO_CLK 0
#define LEDC_INTR_DISABLE 0
typedef struct {int speed_mode,duty_resolution,timer_num,freq_hz,clk_cfg;} ledc_timer_config_t;
typedef struct {int gpio_num,speed_mode,channel,intr_type,timer_sel,duty,hpoint;} ledc_channel_config_t;
esp_err_t ledc_timer_config(const ledc_timer_config_t *c);
esp_err_t ledc_channel_config(const ledc_channel_config_t *c);
esp_err_t ledc_set_duty(int mode,ledc_channel_t ch,uint32_t duty);
esp_err_t ledc_update_duty(int mode,ledc_channel_t ch);
const char *esp_err_to_name(esp_err_t e);
