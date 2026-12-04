# BCM R8 — teste comparativo Cluster

Preserva a pinagem R7 e a aplicação BCM1/PWM. Projeto separado, sem build ou sdkconfig gerado. ESP32 original, ESP-IDF 6.x com driver legado, Bluetooth SPP. Preferir a mesma instalação do Cluster funcional; confirmar `idf.py --version` e `$env:IDF_PATH`.

Abra bcm_esp32, selecione o ESP-IDF, execute `idf.py set-target esp32`, `idf.py build`, `idf.py -p COM11 flash monitor` (troque COM11 se necessário). Não execute set-target a cada alteração.

Em main/bcm_config.h, BCM_RUN_MODE:
- 0 (padrão): somente RX CAN normal, ACK ativo, sem mensagens próprias, sem OLED/BT/sensores. CANoe gera 0x100, 500 ms, CAN1 físico, 500 kbit/s, sample point 75%, standard DLC 8, dados 00 00 26 00 00 00 00 00. RX100 deve aumentar e V=38.
- 1: teste TX CAN 0x200 fixo a cada 100 ms, single shot, sem sensores/BT/OLED. CANoe em Normal, todos geradores OFF. Esperado Rx 200, dados 49 A6 B3 73 00 00 00 00. BUS-OFF para o teste, reinicie para repetir.
- 2: aplicação completa, CAN RX 0x100 / TX 0x200 independente, PWM, OLED, Bluetooth BCM1 para Android R7. CANoe gera apenas 0x100 (ou PCM físico gera; nunca os dois). O TX da BCM usa retransmissão normal e evita acumular frames, recuperação de bus-off.

DBC padrão BCM_R8_SIMPLES.dbc: duas mensagens, 9 sinais; velocidade byte 2 conforme código PCM de referência. Alternativa BCM_R8_SIMULACAO_BYTE0.dbc somente quando BCM_PCM_SPEED_BYTE=0, para simulação DBC antigo. Não importe ambos ao mesmo tempo. Não usar com Cluster que espera byte 1 sem acordo entre grupos.

Compare modo 0 no ambiente antigo e no novo, mantendo placa, cabo, terminação e parâmetros idênticos. Se persistir RX100=0 com BUS_ERR crescente, teste o Cluster físico na mesma bancada com seus geradores desligados, confira níveis RXD, alimentação, continuidade e 60 ohms com tudo desligado. Nunca faça jumper TX/RX com TJA1050 soldado. Não use TX Self-ACK para validar comunicação real.

Limites: não foi compilado com ESP-IDF nem testado fisicamente. Os testes host validam apenas lógica PCM e payload/PWM.
