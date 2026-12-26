## LAB - WiFi HTTP Request

**Board:** Franzininho WiFi LAB01 (ESP32-S2)  
**ESP-IDF:** builds with 6.1 and 5.5

### How to use

1. Run `idf.py menuconfig` and open Example Configuration to set the network and the password.
2. Run `idf.py build flash monitor`.
3. The log shows the exchange rates in JSON and `Status = 200`. Press RESET to repeat the request.
4. To test another API, change Request URL in the same menu. Keep your API keys out of public repositories.

Using another board? See [Using Another Board](../../README.md#using-another-board).

When switching ESP-IDF versions, delete the `build` folder and the `sdkconfig` and `dependencies.lock` files before building. The board settings are restored from `sdkconfig.defaults`.

### How it works

The project uses the open endpoint of [ExchangeRate-API](https://www.exchangerate-api.com), which does not need a key. The rates are updated once a day and the number of requests is limited, so the program makes only one.

In HTTPS, the server is checked with the root certificates that come with ESP-IDF, enabled by `crt_bundle_attach`.

This code is part of the course "Academia ESP32 Profissional" by Fábio Souza
The course is available on https://cursos.embarcados.com.br/cursos/academia-esp32-profissional/

This example code Creative Commons Attribution 4.0 International License. When using the code, you must keep the above copyright notice, this list of conditions and the following disclaimer in the source code. (http://creativecommons.org/licenses/by/4.0/)

    Author: Fábio Souza
    This code is for teaching purposes only.
    No warranty of any kind is provided.
