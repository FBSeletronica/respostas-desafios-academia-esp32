## Challenge 7 - Battery Data Logger

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### What you need

The Franzininho WiFi LAB01 (LDR on GPIO1 and button on GPIO2), a Wi-Fi network and an MQTT client.

### How to use

1. Run `idf.py menuconfig` and select *Data Logger Configuration*. Set your network and choose a topic of your own: the default broker is public. For the first test, use an interval of 10 seconds and 3 readings per transmission.
2. Run `idf.py build flash monitor` and subscribe to the topic in the MQTT client.
3. After 3 readings, the board connects and publishes them in a single message:

   ```json
   {"samples":[{"time":1767225600,"light_mv":1200,"temp":27.5}]}
   ```

4. Press the button on GPIO2 to send the readings now.
5. Turn off your router and wait for a transmission. The readings are saved in the flash. Turn it on again: they are sent in the next transmission.
6. To use the deep sleep, disable *Test mode* in `menuconfig` and flash again. The USB port disappears while the board sleeps, so follow the messages in the MQTT client. To flash the board again, hold BOOT, press RESET and release BOOT.

Using another board? See [Using Another Board](../README.md#using-another-board). The chip needs ext0 wakeup and an internal temperature sensor, as the ESP32-S2 and the ESP32-S3.

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

- `main.c`: the cycle. The readings stay in the RTC memory, which keeps its content during the deep sleep.
- `sensors.c`: LDR and internal temperature sensor.
- `uplink.c`: Wi-Fi, time and MQTT. It is used only once in each batch, because the Wi-Fi is what consumes the most. The messages use QoS 1, and the readings are erased only after the broker confirms them.
- `storage.c`: file with the readings that could not be sent.

The clock is set in the first transmission. The times of the readings made before that are corrected. If there is no network in the first batch, these readings are saved with `"time":0`.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
