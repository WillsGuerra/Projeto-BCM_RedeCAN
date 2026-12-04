idf_component_register(
    SRCS "adc_shared.c" "bcm_esp32.c" "bluetooth_serial.c" "botao.c"
         "can_bcm.c" "dimmer_interno.c" "encoder.c"
         "farol.c" "leds.c" "luminosidade.c" "oled_display.c"
         "pisca_alerta.c" "seta.c" "trava_portas.c"
         "velocidade_limpador.c" "velocidade_veiculo.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_driver_gpio esp_driver_i2c esp_driver_ledc driver esp_adc
                  esp_timer nvs_flash bt
)
