Execute a partir da raiz bcm_esp32 com GCC:

```
gcc -std=c11 -Wall -Wextra -Werror -Itests/host -Imain tests/host/test.c main/leds.c -o /tmp/test_bcm_r6
/tmp/test_bcm_r6
```

Os headers em tests/host simulam LEDC e timer para testar a lógica, não o hardware. Não usar no firmware.
