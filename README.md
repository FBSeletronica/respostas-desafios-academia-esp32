# Academia ESP32 Profissional - Challenge and Lab Solutions

This repository contains one possible solution for the challenges and labs of the course "Academia ESP32 Profissional" by Fábio Souza. Try to solve each one before looking at the code.

The course is available at:
https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

## Challenges

| Folder | Challenge |
| --- | --- |
| [1-Desafio](1-Desafio) | Environmental monitoring with MQTT |
| [2-Desafio](2-Desafio) | Smart school bell |
| [3-Desafio](3-Desafio) | Home automation with ESP-NOW and MQTT |
| [4-Desafio](4-Desafio) | Smart doorbell |
| [5-Desafio](5-Desafio) | Updates with version detection |
| [6-Desafio](6-Desafio) | Smart plug with ESP RainMaker |
| [7-Desafio](7-Desafio) | Battery data logger |

## Labs

The solutions of the labs are in the [LABs](LABs) folder.

The course uses ESP-IDF 6.1, and the projects also build with 5.5.

## Using Another Board

The projects are configured for the Franzininho WiFi LAB01 (ESP32-S2). To use another board:

1. **Select the chip.** Run this inside the project folder, using `esp32`, `esp32s3`, `esp32c3`, `esp32c6`, etc.:

   ```bash
   idf.py set-target esp32s3
   ```

   This command recreates `sdkconfig`, so select the chip before changing anything in `menuconfig`.

2. **Check the console.** If your board uses a USB-to-serial converter and nothing shows up in the monitor, run `idf.py menuconfig` and select *Component config > ESP System Settings > Channel for console output > Default: UART0*.

3. **Change the pins** in the code or in `menuconfig`.

4. **Check the DAC.** Challenges 2 and 4 use the DAC, which exists only in the ESP32 and ESP32-S2.
