/******************************************************************************
* Challenge 5 - Updates with Version Detection
* Downloads the files from the update server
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
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "sdkconfig.h"

#include "download.h"

#define BUFFER_SIZE 2048

static const char *TAG = "download";

static esp_err_t receive(esp_http_client_handle_t client, download_start_cb_t on_start,
                         download_data_cb_t on_data, void *arg)
{
    esp_err_t err = esp_http_client_open(client, 0);
    if (err != ESP_OK) {
        return err;
    }

    int64_t size = esp_http_client_fetch_headers(client);
    int status = esp_http_client_get_status_code(client);
    if (size < 0 || status != 200) {
        ESP_LOGE(TAG, "Status %d", status);
        return ESP_ERR_INVALID_RESPONSE;
    }
    if (esp_http_client_is_chunked_response(client)) {
        size = -1;
    }
    if (on_start != NULL && (err = on_start(size, arg)) != ESP_OK) {
        return err;
    }

    uint8_t *buffer = malloc(BUFFER_SIZE);
    if (buffer == NULL) {
        return ESP_ERR_NO_MEM;
    }
    int count;
    while ((count = esp_http_client_read(client, (char *)buffer, BUFFER_SIZE)) > 0) {
        err = on_data(buffer, count, arg);
        if (err != ESP_OK) {
            break;
        }
    }
    free(buffer);

    /* The connection can be lost in the middle: only a complete file is accepted */
    if (err == ESP_OK && (count < 0 || !esp_http_client_is_complete_data_received(client))) {
        err = ESP_ERR_INVALID_SIZE;
    }
    return err;
}

esp_err_t download(const char *file, download_start_cb_t on_start, download_data_cb_t on_data, void *arg)
{
    char url[256];
    if (snprintf(url, sizeof(url), "%s/%s", CONFIG_UPDATE_SERVER_URL, file) >= sizeof(url)) {
        return ESP_ERR_INVALID_SIZE;
    }

    esp_http_client_config_t config = {
        .url = url,
        .timeout_ms = 10000,
        .crt_bundle_attach = esp_crt_bundle_attach,     // Used only with https://
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        return ESP_FAIL;
    }
    esp_err_t err = receive(client, on_start, on_data, arg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s: %s", url, esp_err_to_name(err));
    }
    esp_http_client_close(client);
    esp_http_client_cleanup(client);
    return err;
}
