## LAB - Waveforms with the DAC

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py menuconfig` and open Waveform Configuration to choose the wave, the frequency and the peak value.
2. Run `idf.py build flash monitor`.
3. Connect an oscilloscope to GPIO18 (DAC channel 1) to see the signal.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

One period of the wave is calculated once and stored in memory. The DMA sends it to the DAC again and again, without using the CPU.

The DAC has 8 bits: 0 is close to 0 V and 255 is close to the supply voltage. Only the ESP32 (GPIO26) and the ESP32-S2 (GPIO18) have a DAC.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
