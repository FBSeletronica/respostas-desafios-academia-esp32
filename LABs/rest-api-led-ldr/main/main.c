/******************************************************************************
* LAB - REST API for the LED and the LDR
* Reads and controls the board through HTTP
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
#include <stdbool.h>
#include <stdio.h>
#include "driver/gpio.h"
#include "nvs_flash.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "cJSON.h"
#include "mdns.h"
#include "wifi.h"

#define HOSTNAME        "lab01"

#define LED_PIN         12
#define LDR_CHANNEL     ADC_CHANNEL_0   //GPIO1 on the ESP32-S2

#define BODY_MAX_SIZE   64

static const char *TAG = "REST API";

static bool led_on = false;
static adc_oneshot_unit_handle_t adc_handle;

//page added to the firmware by EMBED_TXTFILES, in CMakeLists.txt
extern const char index_html[] asm("_binary_index_html_start");

static void set_led(bool on)
{
    led_on = on;
    gpio_set_level(LED_PIN, on);
}

//GET /
static esp_err_t index_get_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_sendstr(req, index_html);
}

//GET /api/v1/status
static esp_err_t status_get_handler(httpd_req_t *req)
{
    int ldr;
    if (adc_oneshot_read(adc_handle, LDR_CHANNEL, &ldr) != ESP_OK)
    {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Error reading the LDR");
    }

    char json[48];
    snprintf(json, sizeof(json), "{\"led\": %s, \"ldr\": %d}", led_on ? "true" : "false", ldr);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, json);
}

//POST /api/v1/led
static esp_err_t led_post_handler(httpd_req_t *req)
{
    char body[BODY_MAX_SIZE + 1];
    size_t received = 0;

    if (req->content_len == 0 || req->content_len > BODY_MAX_SIZE)
    {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Send {\"on\": true} or {\"on\": false}");
    }

    //the body can arrive in parts
    while (received < req->content_len)
    {
        int count = httpd_req_recv(req, body + received, req->content_len - received);
        if (count <= 0)
        {
            return ESP_FAIL;                        //closes the connection
        }
        received += count;
    }
    body[received] = '\0';

    cJSON *json = cJSON_Parse(body);                //returns NULL if the JSON is invalid
    cJSON *on = cJSON_GetObjectItem(json, "on");    //accepts NULL
    bool valid = cJSON_IsBool(on);
    if (valid)
    {
        set_led(cJSON_IsTrue(on));
    }
    cJSON_Delete(json);

    if (!valid)
    {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Send {\"on\": true} or {\"on\": false}");
    }
    ESP_LOGI(TAG, "LED %s", led_on ? "ON" : "OFF");
    return status_get_handler(req);                 //answers with the new state
}

static void server_start(void)
{
    static const httpd_uri_t uris[] = {
        { .uri = "/",              .method = HTTP_GET,  .handler = index_get_handler },
        { .uri = "/api/v1/status", .method = HTTP_GET,  .handler = status_get_handler },
        { .uri = "/api/v1/led",    .method = HTTP_POST, .handler = led_post_handler },
    };

    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    ESP_ERROR_CHECK(httpd_start(&server, &config));
    for (int i = 0; i < sizeof(uris) / sizeof(uris[0]); i++)
    {
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &uris[i]));
    }
}

static void mdns_start(void)
{
    ESP_ERROR_CHECK(mdns_init());
    ESP_ERROR_CHECK(mdns_hostname_set(HOSTNAME));
    ESP_ERROR_CHECK(mdns_service_add(NULL, "_http", "_tcp", 80, NULL, 0));
}

static void ldr_init(void)
{
    adc_oneshot_unit_init_cfg_t unit = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit, &adc_handle));

    adc_oneshot_chan_cfg_t channel = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, LDR_CHANNEL, &channel));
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

    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    ldr_init();

    wifi_connect();
    mdns_start();
    server_start();
    ESP_LOGI(TAG, "Open http://" HOSTNAME ".local");
}
