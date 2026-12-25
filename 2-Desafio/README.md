## Challenge 2 - Smart School Bell

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### What you need

The Franzininho WiFi LAB01 has everything: OLED display, buttons, RGB LED and buzzer. To hear the `.wav` files, connect an amplifier and a speaker to the DAC output, on GPIO18. Without them, the alarms still sound on the buzzer.

### How to use

1. Run `idf.py menuconfig` and set your network in *WiFi Configuration*. The time zone is in *NTP Configuration* and the default is Brasilia time.
2. Run `idf.py build flash monitor`. The log shows the IP address of the board.
3. Open this address in the browser and add an alarm for the next minutes. The list is saved in the board.
4. At the set time, the buzzer plays and the green LED turns on for one second.

| Button | Function |
| --- | --- |
| A (GPIO2) | Opens the menu and confirms |
| B (GPIO3) | Emergency: red LED, sound and message on the display. Press A to leave |
| Right (GPIO5) | On the main screen, turns the alarms on and off |
| Left (GPIO6) | Goes back |
| Up (GPIO7) and Down (GPIO4) | Move through the menu and the list of alarms |

The link at the bottom of the page shows the event log, with date and time.

Using another board? See [Using Another Board](../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

Each function is a component in the `components` folder:

- `wifi_manager` and `ntp_manager`: network and date and time.
- `nvs_storage`: list of alarms saved in the NVS.
- `alarm_manager`: compares the list with the current time.
- `web_server`: page and API (`GET`, `POST` and `DELETE` on `/alarms`, and `GET /events`).
- `event_log`: event log saved in the SPIFFS.
- `buzzer_manager`, `alarm_audio_manager`, `led_rgb`, `display_manager` and `button_manager`: hardware of the board.

`ssd1306` is a copy of [nopnop2002/esp-idf-ssd1306](https://github.com/nopnop2002/esp-idf-ssd1306).

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
