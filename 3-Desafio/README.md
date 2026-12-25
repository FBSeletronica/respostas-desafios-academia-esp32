## Challenge 3 - Home Automation with ESP-NOW and MQTT

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### What you need

Three boards, one for each project:

| Project | Function | Hardware |
| --- | --- | --- |
| `gateway` | Receives ESP-NOW messages and connects to the MQTT broker | Only the board |
| `node_relay` | Controls the relay | Relay or LED on GPIO14 |
| `node_button` | Sends the button or the motion sensor | Button or sensor on GPIO2 |

### How to use

1. **Gateway:** run `idf.py menuconfig`. Set your network in *WiFi Configuration* and choose a *Base topic* of your own in *MQTT Configuration*. The default broker is public: anyone who knows the topic can control your relay.
2. Run `idf.py build flash monitor`. Write down the MAC address and the Wi-Fi channel shown in the log.
3. **Relay and button:** in each project, run `idf.py menuconfig` and set the MAC address and the channel in *Node Configuration*. Then run `idf.py build flash monitor`.
4. With the gateway running, press RESET on the relay node. The gateway registers it.
5. Press the button. The relay changes state.

To use a motion sensor, select *Motion sensor* in *Node type*. The button and the sensor control the relay with the same *Node ID*.

### Dashboard

Use any MQTT client, such as an app on your phone, connected to the same broker. Replace `home` with your *Base topic*:

| Topic | Direction | Message |
| --- | --- | --- |
| `home/0/1/event` | Received | Button 1 was pressed |
| `home/1/1/event` | Received | Sensor 1: `"command":1` with motion, `0` without |
| `home/2/1/event` | Received | Relay node 1 was powered on |
| `home/2/1/set` | Sent | `{"command": 1}` turns relay 1 on and `{"command": 0}` turns it off |

### If the nodes do not reach the gateway

- The nodes and the gateway must be on the same channel. The router can change its channel: check the log of the gateway again, or set a fixed channel in the router.
- To clear the list of registered nodes, run `idf.py erase-flash` in the gateway and flash it again.

Using another board? See [Using Another Board](../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
