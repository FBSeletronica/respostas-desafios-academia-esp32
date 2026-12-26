## LAB - LED State with Bluetooth LE

**Board:** ESP32 or another chip with Bluetooth LE, such as ESP32-S3, ESP32-C3 or ESP32-C6. It does not run on the Franzininho WiFi LAB01 (ESP32-S2).  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py menuconfig` and open Example Configuration to choose the pins of the LED and the button. The default is GPIO2 for the LED and GPIO0 (BOOT) for the button.
2. Run `idf.py build flash monitor`.
3. In the nRF Connect app, connect to `ESP32 BLE LAB` and open the service 0x1815 (Automation IO).
4. Write 1 or 0 (one byte) to the characteristic. The LED changes.
5. Read the characteristic. It returns the state of the LED.
6. Enable the notifications and press BOOT. The LED changes and the new state arrives on the phone.

For another chip, run `idf.py set-target` first, for example `idf.py set-target esp32s3`. See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The project is based on [example 3](https://github.com/FBSeletronica/ESP-IDF-COURSE/tree/main/Bluetooth/BLE-nimBLE-ex3) of the course. What changed:

- `gatt_svc.c`: the characteristic of the LED also has the read and notify flags, and the subscriptions to it are sent to `led.c`.
- `led.c`: stores the connection that subscribed and sends the notification.
- `button.c`: new file, with the task that reads the button.

When the phone disconnects, NimBLE reports the end of the subscription in the same event. After that, the button still changes the LED, without sending anything.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
