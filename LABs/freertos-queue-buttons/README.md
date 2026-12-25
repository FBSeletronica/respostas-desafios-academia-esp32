## LAB - Buttons with Queue

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py build flash monitor`.
2. Press the buttons on GPIO2, GPIO3 and GPIO4. They turn the red (GPIO14), green (GPIO13) and blue (GPIO12) of the LED on and off.
3. Combine the colors and press the button on GPIO5 to turn everything off.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

- The interrupt sends the number of the button to the first queue.
- `button_task` removes the bounce and sends the action to the second queue.
- `led_task` is the only one that controls the LED, so there is no conflict between the buttons.

Each button has its own debounce time. With a single time for all of them, two buttons pressed almost together would lose one of the presses.

Without the LAB01, use three LEDs and four buttons on a breadboard.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
