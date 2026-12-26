## LAB - OLED Display

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Use the 0.96" OLED display (SSD1306, 128x64, I2C) of the board: SDA on GPIO8 and SCL on GPIO9. The jumpers of the OLED must be in place.
2. Run `idf.py build flash monitor`.
3. The display alternates between the messages, with a counter, and a row of hearts.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The driver is in `components/ssd1306`, copied from [esp-idf-ssd1306](https://github.com/nopnop2002/esp-idf-ssd1306) by nopnop2002, under the MIT license.

The image is an array with one bit for each pixel. To use another one, keep the width as a multiple of 8. The pins and the panel are in menuconfig, in SSD1306 Configuration.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
