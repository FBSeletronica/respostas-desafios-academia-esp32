## LAB - Adjustable Blink with GPTimer

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py build flash monitor`.
2. The LED on GPIO12 changes every 500 ms.
3. Press the button on GPIO2 to blink faster and the one on GPIO3 to blink slower, in steps of 100 ms.
4. The time stops at 100 ms and at 1000 ms.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The alarm callback runs in an interrupt, so it only changes the LED. The buttons and the log are in the main task.

When the time changes, the count goes back to zero. Without this, the count could already be above the new alarm value.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
