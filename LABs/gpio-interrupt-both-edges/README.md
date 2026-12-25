## LAB - Interrupt on Both Edges

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py build flash monitor`.
2. Hold the button on GPIO2. The LED on GPIO12 stays on until you release it.
3. Do the same with the button on GPIO3 and the LED on GPIO13.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The change is in `GPIO_INTR_ANYEDGE`, which generates an interrupt on both edges. The interrupt does not tell which edge it was, so the task reads the level of the pin.

The bounce of the button generates several interrupts, so the same message can appear more than once in the log. The LED always ends in the correct state, because the task waits 20 ms before reading the pin.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
