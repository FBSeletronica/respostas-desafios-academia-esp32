## LAB - Task Control

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py build flash monitor`.
2. The counter goes up to 101 in about 10 seconds. The monitor restarts it and the LED on GPIO12 blinks.
3. Press the button on GPIO3. The monitor is deleted, and the counter keeps going after 100.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

- `vTaskCounter` counts and `vTaskMonitor` checks the value. When it is above 100, the monitor deletes the task and creates it again.
- The handle of the monitor becomes `NULL` after it is deleted, so the next press does not try to delete it again.
- The priorities avoid deleting a task in the middle of a log message. The comment in the code explains the reason.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
