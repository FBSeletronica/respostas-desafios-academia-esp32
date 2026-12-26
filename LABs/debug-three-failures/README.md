## LAB - Find the Three Failures

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py build flash monitor`.
2. Press the buttons on GPIO2, GPIO3 and GPIO4. The board does not restart and the LED on GPIO12 never stops blinking.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The project with the failures is in [debugging/lab-find-the-failures](https://github.com/FBSeletronica/ESP-IDF-COURSE/tree/main/debugging/lab-find-the-failures), in the repository of the course examples.

| Button | Task | What you see | Cause | Correction |
| --- | --- | --- | --- | --- |
| GPIO2 | `sensor` | Restart with `LoadProhibited` | `find_sensor` returns `NULL` and the code uses the pointer | Check the pointer before using it |
| GPIO3 | `report` | Restart with `Stack canary watchpoint triggered` | A buffer of 2048 bytes in a stack of 2048 bytes | Larger stack |
| GPIO4 | `measure` | The LED stops and the log shows `Task watchdog got triggered` | An empty loop in a high-priority task uses all the CPU time, and `adc_task` never runs | Wait with a semaphore |

The first two leave a core dump in the flash, which `idf.py coredump-info` shows. The third one does not restart the board, so the clue is the watchdog message, with the name of the task.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
