## LAB - ESP-NOW with Confirmation: Receiver

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py build flash monitor`.
2. The log shows the MAC address of this board every 5 seconds. Copy it to the [esp-now-ack-sender](../esp-now-ack-sender).
3. When the button of the sender is pressed, the LED on GPIO14 changes state and the confirmation is sent.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The receive callback gives the MAC address of the sender in `src_addr`. The program adds this address as a peer the first time and uses it to answer.

The callback runs in the WiFi task, so it only puts the message in a queue. The LED and the answer are handled by the main task.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
