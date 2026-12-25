## LAB - Independent Fades

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py build flash monitor`.
2. The LED on GPIO12 turns on in 2 seconds and off in 1 second.
3. The LED on GPIO13 turns on in 1 second and off in 3 seconds.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

`LEDC_FADE_WAIT_DONE` blocks the task until the end of the fade. With a single loop, one LED would wait for the other. With one task for each LED, the fades are independent.

The LEDs share the timer, because the frequency is the same, but each one has its own channel.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
