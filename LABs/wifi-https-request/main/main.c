/******************************************************************************
* LAB - WiFi HTTP Request
* Connects to WiFi and reads an API with HTTPS
*
* This code is a solution for a lab of the course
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
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "wifi.h"
#include "sdkconfig.h"

static const char *TAG = "HTTPS REQUEST";

static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    if (evt->event_id == HTTP_EVENT_ON_DATA)
    {
        //the body arrives in parts. This works for responses with or without chunks
        printf("%.*s", evt->data_len, (char *)evt->data);
    }
    return ESP_OK;
}

static void http_request(void)
{
    esp_http_client_config_t config = {
        .url = CONFIG_REQUEST_URL,
        .event_handler = http_event_handler,
        .crt_bundle_attach = esp_crt_bundle_attach,     //root certificates used to check the server
        .timeout_ms = 10000,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL)
    {
        ESP_LOGE(TAG, "Invalid URL");
        return;
    }

    esp_err_t err = esp_http_client_perform(client);
    printf("\n");
    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "Status = %d", esp_http_client_get_status_code(client));
    }
    else
    {
        ESP_LOGE(TAG, "Request failed: %s", esp_err_to_name(err));
    }
    esp_http_client_cleanup(client);
}

static void http_task(void *arg)
{
    http_request();
    vTaskDelete(NULL);
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    if (wifi_connect() != ESP_OK)
    {
        ESP_LOGE(TAG, "No WiFi connection. Check the network and the password in menuconfig");
        return;
    }
    xTaskCreate(http_task, "http_task", 8192, NULL, 5, NULL);      //TLS needs a larger stack
}
