/******************************************************************************
* LAB - Dollar Exchange Rate with JSON
* Reads one value from the JSON response of an API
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
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "json_parser.h"
#include "wifi.h"

#define REQUEST_URL     "https://open.er-api.com/v6/latest/USD"
#define RESPONSE_SIZE   8192

static const char *TAG = "EXCHANGE RATE";

typedef struct {
    char *data;
    size_t length;
    bool overflow;
} response_t;

static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    if (evt->event_id == HTTP_EVENT_ON_DATA)
    {
        response_t *response = evt->user_data;

        //the response arrives in parts: joins them, leaving 1 byte for the null character
        if (response->length + evt->data_len < RESPONSE_SIZE)
        {
            memcpy(response->data + response->length, evt->data, evt->data_len);
            response->length += evt->data_len;
            response->data[response->length] = '\0';
        }
        else
        {
            response->overflow = true;
        }
    }
    return ESP_OK;
}

static esp_err_t http_get(const char *url, response_t *response)
{
    esp_http_client_config_t config = {
        .url = url,
        .event_handler = http_event_handler,
        .user_data = response,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = 10000,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL)
    {
        return ESP_FAIL;
    }

    esp_err_t err = esp_http_client_perform(client);
    int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Request failed: %s", esp_err_to_name(err));
        return err;
    }
    if (status != 200 || response->overflow)
    {
        ESP_LOGE(TAG, "Status %d, response %s", status, response->overflow ? "too large" : "not expected");
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "Response with %u bytes", (unsigned)response->length);
    return ESP_OK;
}

//gets rates.BRL. Returns ESP_FAIL if the JSON is not as expected
static esp_err_t parse_rate(const char *json, float *rate)
{
    jparse_ctx_t ctx;
    char result[16];
    esp_err_t err = ESP_FAIL;

    if (json_parse_start(&ctx, json, strlen(json)) != 0)
    {
        ESP_LOGE(TAG, "Invalid JSON");
        return ESP_FAIL;
    }

    if (json_obj_get_string(&ctx, "result", result, sizeof(result)) != 0 || strcmp(result, "success") != 0)
    {
        ESP_LOGE(TAG, "The API did not return success");
    }
    else if (json_obj_get_object(&ctx, "rates") != 0)
    {
        ESP_LOGE(TAG, "Object \"rates\" not found");
    }
    else
    {
        if (json_obj_get_float(&ctx, "BRL", rate) == 0)
        {
            err = ESP_OK;
        }
        else
        {
            ESP_LOGE(TAG, "Field \"BRL\" not found");
        }
        json_obj_leave_object(&ctx);
    }

    json_parse_end(&ctx);
    return err;
}

static void exchange_rate_task(void *arg)
{
    response_t response = {
        .data = calloc(1, RESPONSE_SIZE),
    };
    float rate;

    if (response.data == NULL)
    {
        ESP_LOGE(TAG, "Not enough memory");
    }
    else if (http_get(REQUEST_URL, &response) == ESP_OK && parse_rate(response.data, &rate) == ESP_OK)
    {
        ESP_LOGI(TAG, "1 USD = %.2f BRL", rate);
    }

    free(response.data);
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
    xTaskCreate(exchange_rate_task, "exchange_rate", 8192, NULL, 5, NULL);      //TLS needs a larger stack
}
