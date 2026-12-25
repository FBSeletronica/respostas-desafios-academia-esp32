## LAB - LDR with ADC

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py build flash monitor`.
2. Cover the LDR and then point a light at it. Write down the values shown in the log.
3. Change `LIMIT` in `main/main.c` to a value between them and flash again.
4. The LED on GPIO12 turns on when the value goes above the limit.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The program compares the reading with `LIMIT`. The LED turns off only when the value falls 300 below the limit (`HYSTERESIS`). Without this difference, the noise of the reading would make the LED blink near the limit.

Whether the value rises or falls with the light depends on the position of the LDR in the circuit. To invert the behavior, swap `true` and `false`.

The ESP32-S2 returns values from 0 to 8191 (13 bits). In the other chips, the range is from 0 to 4095, so the limit must be lower.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
