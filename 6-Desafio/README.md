## Challenge 6 - Smart Plug with ESP RainMaker

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### What you need

The Franzininho WiFi LAB01, or two relays (GPIO12 and GPIO13) and two buttons (GPIO2 and GPIO3), and the ESP RainMaker app on your phone.

### How to use

1. To change the pins, or to use relay modules that turn on with a low level, run `idf.py menuconfig` and select *Smart Plug Configuration*.
2. Run `idf.py build flash monitor`. The first build needs internet access to download the RainMaker components.
3. Add the board to the app with the QR code shown in the monitor. See [Adding the Board to the App](https://github.com/FBSeletronica/ESP-RAINMAKER-COURSE#adding-the-board-to-the-app).
4. Turn the plugs on and off in the app and with the buttons. The app follows the buttons.
5. Set *Time limit (min)* to 1 and turn the plug on. After one minute, it turns off and the phone receives an alert.
6. Restart the board. The plugs go back to the last state.

To erase the Wi-Fi credentials, hold BOOT for 3 seconds. To restore the factory settings, hold it for 10 seconds.

Using another board? See [Using Another Board](../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

- `main.c` creates one RainMaker device for each plug, with name, power and time limit. Schedules and scenes are enabled and can be created in the app.
- `plug.c` controls the relays, the buttons and the timers. It does not know RainMaker, and the buttons work without a network.
- The parameters use `PROP_FLAG_PERSIST`: RainMaker saves them and sends them to `write_cb()` at startup. If the plug was on, the time limit starts again.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
