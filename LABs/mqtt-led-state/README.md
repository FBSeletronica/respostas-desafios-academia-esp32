## LAB - LED Control and State with MQTT

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py menuconfig` and open Example Configuration to set the network, the password and a device name that only you use. The broker is public.
2. Run `idf.py build flash monitor`.
3. In an MQTT client, connect to the same broker and subscribe to `academia-esp32/YOUR_NAME/#`.
4. Publish `ON` or `OFF` to `academia-esp32/YOUR_NAME/led/set`. The LED on GPIO12 changes and the new state arrives in `led/state`.
5. Turn off the board. After about 25 seconds, `offline` arrives in `status`.
6. Turn the WiFi router off and on. The LED responds again after the reconnection.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The commands and the state use different topics, so whoever sends a command knows if it was executed. The state and the status are published with retain: a client that connects later receives the last value at once.

The broker sends the Last Will when the board disappears without disconnecting. The subscription is made in the connection event, because it is lost in each new session.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
