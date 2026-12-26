## LAB - UART Command Terminal

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Connect a USB-to-serial converter (3.3 V) to UART0: TX on GPIO43 and RX on GPIO44. Also connect the GND.
2. Open a serial terminal on the converter at 115200 bps, with line ending CR, LF or both.
3. Run `idf.py build flash monitor`.
4. Send `LED ON`, `LED OFF` and `STATUS`. Any other text returns `ERRO: comando desconhecido`.
5. Send a line with more than 32 characters. The program rejects it and accepts the next command.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The UART delivers the characters in parts: one read can bring half a command or two commands. The program joins the characters in a buffer and only runs the command when the line ends.

The size of the buffer is checked before each character is stored. The rest of a long line is discarded.

If you do not see what you type, turn on the local echo of the terminal.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
