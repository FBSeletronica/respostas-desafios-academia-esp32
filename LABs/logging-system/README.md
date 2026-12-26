## LAB - Logging

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py build flash monitor`.
2. Compare the messages of the three rounds. In the third one, only the SENSOR tag shows the Debug and Verbose messages.
3. In `idf.py menuconfig`, open Component config > Log > Log Level, change the maximum level to Info and run it again. The Debug and Verbose messages disappear, because they are not compiled.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The maximum level, in menuconfig, defines which messages are compiled into the firmware. This project uses Verbose. `esp_log_level_set` chooses, at runtime, which of them are shown for each tag.

Levels: 0 none, 1 error, 2 warning, 3 info, 4 debug, 5 verbose.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
