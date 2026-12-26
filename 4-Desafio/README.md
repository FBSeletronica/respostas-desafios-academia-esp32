## Challenge 4 - Smart Doorbell

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### What you need

- The Franzininho WiFi LAB01 with the OLED display.
- An amplifier module with a speaker, connected to GPIO18 (DAC) and GND. Do not connect a speaker directly to the pin. Without the amplifier, everything else works.
- A Wi-Fi network and an MQTT client.

| Function | GPIO |
| --- | --- |
| Doorbell button | 2 |
| Setup button | 3 |
| RGB LED | 14, 13 and 12 |
| OLED display | 8 (SDA) and 9 (SCL) |
| Sound (DAC) | 18 |

### How to use

1. Run `idf.py build flash monitor`. The sound is written to the SPIFFS partition together with the firmware.
2. In the first start, the board opens the setup. Connect your phone to the network shown on the display (`DOORBELL-XXXX`, password `doorbell`) and open `http://192.168.4.1`.
3. Fill in your Wi-Fi network and choose a topic of your own: the default broker is public. The board saves the settings and restarts.
4. In the MQTT client, subscribe to the topic. Press the button on GPIO2: the sound, the LED and the display start at once, and the notification arrives:

   ```json
   {"device":"Front door","event":"ring","count":1,"time":1767225600}
   ```

5. To open the setup again, hold the button on GPIO3 and press the doorbell.
6. To use the deep sleep, disable *Test mode* in `menuconfig`, in *Doorbell Configuration*, and flash again. The USB port disappears while the board sleeps, so follow the display and the MQTT client. To flash the board again, hold BOOT, press RESET and release BOOT.

Using another board? See [Using Another Board](../README.md#using-another-board). The chip needs a DAC: only the ESP32 (GPIO26) and the ESP32-S2 (GPIO18) have it. On the ESP32, change the pins of the display in *SSD1306 Configuration* and the ones in `main.c` and `light.c`.

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

- `main.c`: wakes up with the button, does everything and goes back to sleep. The sound, the LED and the notification have one task each, so the visitor does not wait for the Wi-Fi.
- `sound.c`: reads the .wav file from the SPIFFS partition and plays it with the DAC and the DMA.
- `light.c`: goes through the colors with the PWM fades.
- `screen.c`: messages on the OLED display, which is turned off before the sleep.
- `notifier.c`: Wi-Fi, time and MQTT. The Wi-Fi is on only during the transmission. The clock keeps running during the sleep and is updated once a day.
- `provisioning.c`: network and setup page. It closes after 5 minutes, because of the battery.
- `settings.c`: settings in the NVS.

To change the sound, replace `data/doorbell.wav` with another PCM file of 8 or 16 bits. The partition has 256 KB. On the ESP32, use at least 22050 Hz. `tools/make_sound.py` creates the original one.

The display driver is [esp-idf-ssd1306](https://github.com/nopnop2002/esp-idf-ssd1306), by nopnop2002, under the MIT license.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
