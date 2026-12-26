## LAB - Custom Partitions

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py partition-table` to check the table before flashing.
2. Run `idf.py build flash monitor`.
3. The log lists the five partitions: nvs (24 KB), phy_init (4 KB), factory (1536 KB), storage (512 KB) and files (256 KB).

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The table is in `partitions.csv`. In menuconfig, Partition Table > Custom partition table CSV makes the project use it. This choice is already in `sdkconfig.defaults`.

The offsets are empty, so ESP-IDF calculates them. App partitions start at multiples of 64 KB (0x10000) and data partitions at multiples of 4 KB (0x1000).

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
