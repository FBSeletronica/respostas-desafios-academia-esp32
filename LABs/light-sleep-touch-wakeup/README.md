## LAB - Light Sleep with Touch Wakeup

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. The log uses UART0 (TX on GPIO43, RX on GPIO44), because the USB of the ESP32-S2 disconnects during light sleep. Connect a USB-to-serial converter to these pins.
2. Run `idf.py build flash monitor` with the board in download mode to flash it. Then open the monitor on the port of the converter: `idf.py -p PORT monitor`.
3. Do not touch the pad for the first 2 seconds.
4. Touch the T7 contact (GPIO7), on the edge of the board. The log shows the wakeup and how long the chip slept.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The code reads the pad without a finger and uses this value to calculate the wakeup threshold. In the ESP32-S2 and ESP32-S3, the reading goes up with the touch. In the ESP32, it goes down.

The touch functions are the ones used in the `SLEEP/deep-sleep` example of the course. They are from the previous driver, so `sdkconfig.defaults` has `CONFIG_TOUCH_SUPPRESS_DEPRECATE_WARN`. Without it, the build stops in ESP-IDF 6.

In the ESP32, use GPIO32 instead: run `idf.py set-target esp32` before building.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
