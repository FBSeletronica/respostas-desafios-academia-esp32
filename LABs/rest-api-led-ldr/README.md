## LAB - REST API for the LED and the LDR

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py menuconfig` and open Example Configuration to set the network and the password.
2. Run `idf.py build flash monitor`.
3. Open `http://lab01.local` in the browser. The page shows the LDR and has a button for the LED on GPIO12.
4. Open `http://lab01.local/api/v1/status` to see the JSON.
5. Test the POST, for example with curl:

   ```bash
   curl -i -X POST http://lab01.local/api/v1/led -d '{"on": true}'
   curl -i -X POST http://lab01.local/api/v1/led -d 'invalid'
   ```

   The second one returns the code 400. In the Windows Command Prompt, use `-d "{\"on\": true}"`.
6. If `lab01.local` does not open, use the IP address shown in the log.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The GET only reads and the POST changes the LED. The POST answers with the new state.

The server checks the size of the body before reading it and only accepts `on` with `true` or `false`. The page in `main/index.html` uses the same API.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
