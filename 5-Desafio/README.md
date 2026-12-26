## Challenge 5 - Updates with Version Detection

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### What you need

The board, a Wi-Fi network and a computer with Python on the same network. The computer is the update server.

### Prepare

1. In the ESP-IDF terminal, install the tool that creates the deltas: `pip install -r tools/requirements.txt`. It is compiled during the installation: on Ubuntu, run `sudo apt install build-essential python3-dev` first; on Windows, install the Microsoft C++ Build Tools. Without it, only the Delta OTA is not available.
2. Run `idf.py menuconfig` and open *Update Manager Configuration*. Set your network, the address of the computer (`http://YOUR_PC_IP:8070`) and a password for the updates.
3. Run `idf.py build flash monitor`. The log shows `First start of v1.0.0` and the IP address of the board.
4. Publish this version, so the next deltas can use it:

   ```bash
   python tools/publish.py
   ```

5. In another terminal, inside this folder, start the server: `python3 -m http.server 8070 --directory server` (on Windows, use `python`).
6. Open the IP address of the board in the browser.

### Test the updates

**Firmware (full or delta)**

1. Change `PROJECT_VER` in `CMakeLists.txt` to `1.1.0`. Change something else too, such as a text in `main/index.html`.
2. Run `idf.py build` and `python tools/publish.py`. Do not flash the board.
3. In the page, refresh the list, choose *Full firmware* or *Delta OTA* and the version. The user is `admin` and the password is the one from `menuconfig`.
4. The board restarts and shows `Updated to v1.1.0 (it was v1.0.0)`.

To test the other type, go back to 1.0.0 with the full firmware.

**Only the files**

1. Change `data/changelog.txt` and the number in `data/version.txt`.
2. Run `idf.py build` and `python tools/publish.py`.
3. In the page, choose *Files (SPIFFS)*. The changelog changes, the firmware stays the same and the board does not restart.

**Automatic return**

1. Change `PROJECT_VER` to `1.2.0` and add `abort();` to the beginning of `app_main`.
2. Build, publish and install. The new firmware fails and the board goes back to the previous one, showing `The update to v1.2.0 failed`.

If the list does not appear, open `http://YOUR_PC_IP:8070/catalog.json` in the browser of your phone. If it does not open, allow port 8070 in the firewall of the computer.

Using another board? See [Using Another Board](../README.md#using-another-board). The flash needs at least 4 MB.

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

- `version.c`: compares the running version with the one saved in the NVS. The new version is saved only after the Wi-Fi and the page work. This is also when the firmware is confirmed. If the board restarts before that, the bootloader goes back to the previous one.
- `catalog.c`: reads the list of updates (`catalog.json`) from the server.
- `updater.c`: the three types of update. The full firmware and the result of the delta go to the partition that is not running. The files go directly to the SPIFFS partition.
- `download.c`: used by the list and by the three types. It only accepts complete files.
- `web.c` and `index.html`: page and API. The page is in the firmware, so it works even if the files are damaged.
- `tools/publish.py`: creates the files of the server from the last build.

What is checked before an update is accepted:

| Type | Check |
| --- | --- |
| Full firmware | SHA-256 of the image, project name and version |
| Delta OTA | The same, and the SHA-256 of the running firmware must be the one used to create the delta |
| Files | Size and SHA-256 of the partition |

This project is for a local network. HTTP does not hide the password, and anyone who controls the server can send a firmware to the board. In a product, use HTTPS and signed firmware (Secure Boot).

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
