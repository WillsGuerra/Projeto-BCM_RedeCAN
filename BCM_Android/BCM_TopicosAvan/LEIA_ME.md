# BCM Vehicle Monitor — versão integrada

Abra esta pasta no Android Studio. Projeto Kotlin original, AGP 9.1.1, Gradle 9.3.1, JDK 21, compileSdk 36.1, targetSdk 36, minSdk 24 (Android 7.0). Essas versões foram preservadas porque o ZIP original contém uma APK de build anterior. O SDK de compilação não é a versão mínima do celular. Instale o SDK 36.1 pelo SDK Manager se o IDE solicitar. Não copie o local.properties de outro computador.

## Instalação e teste
1. Sincronize o Gradle e use Run no dispositivo Android (Android 7+ com Bluetooth Classic e SPP).
2. Toque em Demo para testar os indicadores sem placa; dados são explicitamente simulados.
3. Grave o firmware complementar BCM_ESP32_telemetria.zip, ou substitua somente main/bluetooth_serial.c, main/bluetooth_serial.h e main/bcm_esp32.c na última versão da BCM. Preserve quaisquer alterações locais de pinagem.
4. Pareie BCM_ESP32 pelas configurações Bluetooth do telefone. Feche outros terminais SPP. No app, toque em Conectar BCM, aceite a permissão de dispositivos próximos se solicitada, e selecione BCM_ESP32.
5. Gire potenciômetros e encoder, acione botões e envie CAN 0x100 periodicamente a 500 kbps (byte 0 = velocidade em km/h). Ex.: 19 00 00 00 00 00 00 00 (25 km/h). Sem mensagem recente, velocidade aparece ---; não significa falha Bluetooth.
6. Desconectar encerra socket. Ao sair do app, a sessão termina; reconecte ao retornar.

## Protocolo de bancada somente leitura
RFCOMM SPP UUID 00001101-0000-1000-8000-00805F9B34FB. App envia byte ASCII '?' a cada 125 ms; ESP32 responde com linha ASCII delimitada por CRLF:
`BCM1,canValid,speed,internal,ambient,wiper,left,right,hazard,locked,headlight,phase`
canValid, left/right/hazard/locked/phase: 0 ou 1. speed: 0..255 km/h (só válido quando canValid=1). internal/ambient/wiper: 0..100%. headlight: 0 OFF, 1 LANT, 2 BAIXO, 3 ALTO. Exemplo: `BCM1,1,38,70,65,45,1,0,0,1,2,1`.
A interface mostra a posição percentual do limpador, pois o firmware não define níveis discretos. O buzzer aparece REMOVIDO. CAN verde significa recebimento recente de 0x100, não confirma transmissão 0x200. O app é monitor, não comanda atuadores. SPP sem autenticação do enlace (servidor original ESP_SPP_SEC_NONE), somente protótipo isolado, não usar em veículo real. BLE, reconhecimento facial e geofence não fazem parte deste monitor BCM.

## Validação
XML bem formado, IDs conferidos nas duas orientações, drawables presentes. Parser Kotlin testado localmente com dados válidos/inválidos, mensagens fragmentadas, múltiplas mensagens e recuperação após linha excessiva. Não houve build Android completo, teste em aparelho nem build ESP-IDF neste ambiente (SDKs ausentes). A aparência e a integração real precisam ser verificadas no dispositivo.
