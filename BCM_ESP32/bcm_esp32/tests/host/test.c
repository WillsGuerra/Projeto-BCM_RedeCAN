#include "driver/ledc.h"
#include "leds.h"
#include "bcm_can_payload.h"
#include <assert.h>
#include <stdio.h>
#include <stdbool.h>
static int64_t ms;
static bool phase;
static uint32_t duty[8];
static const int pins[]={13,12,14,27,26,15,2,16};
int64_t esp_timer_get_time(void){return ms*1000;}
bool seta_get_blink_phase(void){return phase;}
const char *esp_err_to_name(esp_err_t e){(void)e;return "error";}
esp_err_t ledc_timer_config(const ledc_timer_config_t *c){assert(c->freq_hz==1000 && c->duty_resolution==8);return 0;}
esp_err_t ledc_channel_config(const ledc_channel_config_t *c){assert(c->gpio_num==pins[c->channel]);duty[c->channel]=c->duty;return 0;}
esp_err_t ledc_set_duty(int m,ledc_channel_t c,uint32_t d){(void)m;assert(c>=0&&c<8&&d<=255);duty[c]=d;return 0;}
esp_err_t ledc_update_duty(int m,ledc_channel_t c){(void)m;(void)c;return 0;}
static void expect(int n,int left,int on){for(int i=0;i<8;i++)assert(duty[i]==(left?(i<n):(i>=8-n))*(unsigned)on);}
int main(void){leds_init();leds_set_mode(LED_MODE_DIMMER);for(int d=0;d<256;d++){leds_set_dimmer_raw(d);leds_update();for(int i=0;i<8;i++)assert(duty[i]==(unsigned)d);} leds_set_dimmer_raw(128);
leds_set_mode(LED_MODE_SETA_ESQ);phase=true;ms=100;leds_update();expect(1,1,255);ms=280;leds_update();expect(4,1,255);ms=520;leds_update();expect(8,1,255);phase=false;ms=600;leds_update();expect(0,1,255);
leds_set_mode(LED_MODE_SETA_DIR);phase=true;ms=1100;leds_update();expect(1,0,255);ms=1520;leds_update();expect(8,0,255);phase=false;ms=1600;leds_update();expect(0,0,255);
leds_set_mode(LED_MODE_PISCA_ALERTA);phase=true;leds_update();expect(8,1,255);phase=false;leds_update();expect(0,1,255);leds_set_mode(LED_MODE_DIMMER);leds_update();expect(8,1,128);
uint8_t b[8];for(int n=0;n<64;n++){bcm_can_pack_status(b,n&1,n&2,(n>>2)&3,n&16,n&32,255,128,0);assert(b[0]==((n&31)|((n&32)<<1)));assert(b[1]==255&&b[2]==128&&b[3]==0&&!b[4]&&!b[5]&&!b[6]&&!b[7]);}puts("PWM 256 niveis + setas/pisca + 64 combinacoes CAN: OK (driver simulado)");}
