/******************************************************************************
* Challenge 4 - Smart Doorbell
* Settings saved in the NVS
*
* This code is a solution for a challenge of the course
* "Academia ESP32 Profissional" by Fábio Souza
* The course is available on https://cursos.embarcados.com.br
*
* This example code Creative Commons Attribution 4.0 International License.
* When using the code, you must keep the above copyright notice,
* this list of conditions and the following disclaimer in the source code.
* (http://creativecommons.org/licenses/by/4.0/)

* Author: Fábio Souza
* This code is for teaching purposes only.
* No warranty of any kind is provided.
*******************************************************************************/
#include "nvs.h"

#include "settings.h"

#define NAMESPACE "doorbell"

static void load_text(nvs_handle_t nvs, const char *key, char *value, size_t size)
{
    nvs_get_str(nvs, key, value, &size);    // Not found: keeps the default value
}

void settings_load(settings_t *settings)
{
    *settings = (settings_t) {
        .device = "Front door",
        .broker = "mqtt://mqtt.eclipseprojects.io",
        .topic = "academia-esp32/change-me/doorbell",
    };

    nvs_handle_t nvs;
    if (nvs_open(NAMESPACE, NVS_READONLY, &nvs) != ESP_OK) {
        return;                             // First time: nothing was saved yet
    }
    load_text(nvs, "ssid", settings->ssid, sizeof(settings->ssid));
    load_text(nvs, "password", settings->password, sizeof(settings->password));
    load_text(nvs, "device", settings->device, sizeof(settings->device));
    load_text(nvs, "broker", settings->broker, sizeof(settings->broker));
    load_text(nvs, "topic", settings->topic, sizeof(settings->topic));
    nvs_close(nvs);
}

esp_err_t settings_save(const settings_t *settings)
{
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(NAMESPACE, NVS_READWRITE, &nvs);
    if (err != ESP_OK) {
        return err;
    }

    const struct {
        const char *key;
        const char *value;
    } items[] = {
        { "ssid", settings->ssid },
        { "password", settings->password },
        { "device", settings->device },
        { "broker", settings->broker },
        { "topic", settings->topic },
    };
    for (int i = 0; i < sizeof(items) / sizeof(items[0]) && err == ESP_OK; i++) {
        err = nvs_set_str(nvs, items[i].key, items[i].value);
    }
    if (err == ESP_OK) {
        err = nvs_commit(nvs);
    }
    nvs_close(nvs);
    return err;
}

bool settings_are_valid(const settings_t *settings)
{
    return settings->ssid[0] != '\0';
}
