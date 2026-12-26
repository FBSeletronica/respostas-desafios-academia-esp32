## LAB - ESP-NOW with Confirmation: Sender

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Flash the [esp-now-ack-receiver](../esp-now-ack-receiver) on the other board and copy the MAC address from its log to `receiver_mac`, in `main/main.c`.
2. Run `idf.py build flash monitor`.
3. Press the button on GPIO2. The LED on GPIO14 of the receiver changes state.
4. The log shows `Confirmation received` and the LED on GPIO13 of this board flashes.
5. Turn off the receiver and press the button again. The log shows `No confirmation`.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The send callback of ESP-NOW only says that the other radio received the packet. The confirmation of this lab is a message sent by the receiver after it changes the LED, so it shows that the command was executed.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
