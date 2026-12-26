/******************************************************************************
* Challenge 5 - Updates with Version Detection
* Detects when the firmware version changes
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
#include <stdio.h>
#include <string.h>
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "nvs.h"

#include "version.h"

#define NAMESPACE       "version"
#define KEY_CURRENT     "current"
#define KEY_EXPECTED    "expected"

static const char *TAG = "version";

static char message[128];

const char *version_running(void)
{
    return esp_app_get_description()->version;
}

static void read_key(const char *key, char *value, size_t size)
{
    nvs_handle_t nvs;
    value[0] = '\0';
    if (nvs_open(NAMESPACE, NVS_READONLY, &nvs) != ESP_OK) {
        return;                         // First start: nothing was saved yet
    }
    if (nvs_get_str(nvs, key, value, &size) != ESP_OK) {
        value[0] = '\0';
    }
    nvs_close(nvs);
}

/* Use NULL to erase the key */
static esp_err_t write_key(const char *key, const char *value)
{
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(NAMESPACE, NVS_READWRITE, &nvs);
    if (err != ESP_OK) {
        return err;
    }
    if (value != NULL) {
        err = nvs_set_str(nvs, key, value);
    } else {
        err = nvs_erase_key(nvs, key);
        if (err == ESP_ERR_NVS_NOT_FOUND) {
            err = ESP_OK;
        }
    }
    if (err == ESP_OK) {
        err = nvs_commit(nvs);
    }
    nvs_close(nvs);
    return err;
}

void version_check(void)
{
    char saved[VERSION_SIZE];
    char expected[VERSION_SIZE];
    const char *running = version_running();

    read_key(KEY_CURRENT, saved, sizeof(saved));
    read_key(KEY_EXPECTED, expected, sizeof(expected));

    if (expected[0] != '\0' && strcmp(expected, running) != 0) {
        snprintf(message, sizeof(message), "The update to v%s failed. Still on v%s", expected, running);
        write_key(KEY_EXPECTED, NULL);
        ESP_LOGE(TAG, "%s", message);
        return;
    }

    if (saved[0] == '\0') {
        snprintf(message, sizeof(message), "First start of v%s", running);
    } else if (strcmp(saved, running) != 0) {
        snprintf(message, sizeof(message), "Updated to v%s (it was v%s)", running, saved);
    } else {
        snprintf(message, sizeof(message), "Running v%s", running);
    }
    ESP_LOGI(TAG, "%s", message);
}

void version_confirm(void)
{
    char saved[VERSION_SIZE];

    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK
            && state == ESP_OTA_IMG_PENDING_VERIFY) {
        ESP_ERROR_CHECK(esp_ota_mark_app_valid_cancel_rollback());
        ESP_LOGI(TAG, "New firmware confirmed");
    }

    read_key(KEY_CURRENT, saved, sizeof(saved));
    if (strcmp(saved, version_running()) != 0) {    // Writes to the flash only when it changes
        ESP_ERROR_CHECK_WITHOUT_ABORT(write_key(KEY_CURRENT, version_running()));
    }
    ESP_ERROR_CHECK_WITHOUT_ABORT(write_key(KEY_EXPECTED, NULL));
}

esp_err_t version_expect(const char *version)
{
    return write_key(KEY_EXPECTED, version);
}

const char *version_message(void)
{
    return message;
}
