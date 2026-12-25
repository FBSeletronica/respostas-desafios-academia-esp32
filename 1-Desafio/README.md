## Challenge 1 - Environmental Monitoring with MQTT

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### What you need

- Two boards. With only one, use the publisher and an MQTT app on your phone or computer.
- DHT11 sensor on GPIO15 of the publisher.

### How to use

1. In `desafio1_publisher`, run `idf.py menuconfig`. Set your network in *WiFi Configuration* and choose a *Base topic* of your own in *MQTT Configuration*. The default broker is public: with the default topic, you may receive messages from other people.
2. Run `idf.py build flash monitor`.
3. Do the same in `desafio1_subscriber`, on the second board, with the same *Base topic*.
4. Warm the sensor, or lower `TEMPERATURE_HIGH` in `desafio1.c`. The LED on GPIO14 of the subscriber turns on. It turns off when the values go back to normal.

Using another board? See [Using Another Board](../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

- The publisher reads the sensor every 60 seconds and publishes `esp32/temperature`, `esp32/humidity` and `esp32/alert`, where `esp32` is the *Base topic*.
- `esp32/alert` is `1` when the temperature is above 30 °C or the humidity is above 70 %, and `0` otherwise.
- The subscriber receives `esp32/alert` and controls the LED. If the connection to the broker is lost, it subscribes again when it comes back.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
