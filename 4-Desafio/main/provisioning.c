/******************************************************************************
* Challenge 4 - Smart Doorbell
* Setup page, in a network created by the board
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
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "cJSON.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "sdkconfig.h"

#include "provisioning.h"
#include "screen.h"

#define TIMEOUT_MS      (5 * 60 * 1000)     // Does not leave the Wi-Fi on forever, because of the battery
#define BODY_MAX_SIZE   768

static const char *TAG = "provisioning";

static settings_t *current;
static SemaphoreHandle_t saved;

/* Page added to the firmware by EMBED_TXTFILES, in CMakeLists.txt */
extern const char index_html[] asm("_binary_index_html_start");

static esp_err_t page_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_sendstr(req, index_html);
}

/* GET /api/settings: fills in the page. The password is never sent */
static esp_err_t get_handler(httpd_req_t *req)
{
    cJSON *json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "ssid", current->ssid);
    cJSON_AddStringToObject(json, "device", current->device);
    cJSON_AddStringToObject(json, "broker", current->broker);
    cJSON_AddStringToObject(json, "topic", current->topic);
    char *text = cJSON_PrintUnformatted(json);
    cJSON_Delete(json);
    if (text == NULL) {
        return httpd_resp_send_500(req);
    }
    httpd_resp_set_type(req, "application/json");
    esp_err_t err = httpd_resp_sendstr(req, text);
    cJSON_free(text);
    return err;
}

/* Copies a text field. Returns false if it is missing, empty or too long */
static bool copy_field(const cJSON *json, const char *name, char *value, size_t size)
{
    const char *text = cJSON_GetStringValue(cJSON_GetObjectItem(json, name));
    if (text == NULL || text[0] == '\0' || strlen(text) >= size) {
        return false;
    }
    strcpy(value, text);
    return true;
}

static bool parse_settings(const char *body, settings_t *settings)
{
    cJSON *json = cJSON_Parse(body);
    bool valid = copy_field(json, "ssid", settings->ssid, sizeof(settings->ssid))
                 && copy_field(json, "device", settings->device, sizeof(settings->device))
                 && copy_field(json, "broker", settings->broker, sizeof(settings->broker))
                 && copy_field(json, "topic", settings->topic, sizeof(settings->topic));

    const char *password = cJSON_GetStringValue(cJSON_GetObjectItem(json, "password"));
    if (password == NULL || strlen(password) >= sizeof(settings->password)) {
        valid = false;
    } else if (password[0] != '\0') {
        strcpy(settings->password, password);
    } else if (strcmp(settings->ssid, current->ssid) != 0) {
        settings->password[0] = '\0';       // New network without password
    }                                       // Same network and empty field: keeps the saved password
    cJSON_Delete(json);
    return valid;
}

/* POST /api/settings */
static esp_err_t post_handler(httpd_req_t *req)
{
    static char body[BODY_MAX_SIZE + 1];
    size_t received = 0;

    if (req->content_len > BODY_MAX_SIZE) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Too long");
    }
    while (received < req->content_len) {   // The body can arrive in parts
        int count = httpd_req_recv(req, body + received, req->content_len - received);
        if (count <= 0) {
            return ESP_FAIL;
        }
        received += count;
    }
    body[received] = '\0';

    settings_t settings = *current;
    if (!parse_settings(body, &settings)) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Check the fields");
    }
    esp_err_t err = settings_save(&settings);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Not saved: %s", esp_err_to_name(err));
        return httpd_resp_send_500(req);
    }
    *current = settings;
    ESP_LOGI(TAG, "Settings saved. Network: %s", settings.ssid);
    err = httpd_resp_sendstr(req, "OK");
    xSemaphoreGive(saved);
    return err;
}

static void start_access_point(char *name, size_t name_size)
{
    uint8_t mac[6];
    ESP_ERROR_CHECK(esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP));
    snprintf(name, name_size, "DOORBELL-%02X%02X", mac[4], mac[5]);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();
    wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init_config));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));

    wifi_config_t config = {
        .ap = {
            .password = CONFIG_DOORBELL_SETUP_PASSWORD,
            .max_connection = 2,
            .authmode = WIFI_AUTH_WPA2_PSK,     // The password of your network goes through this one
        },
    };
    config.ap.ssid_len = strlen(name);
    memcpy(config.ap.ssid, name, config.ap.ssid_len);
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

static httpd_handle_t start_server(void)
{
    static const httpd_uri_t uris[] = {
        { .uri = "/",             .method = HTTP_GET,  .handler = page_handler },
        { .uri = "/api/settings", .method = HTTP_GET,  .handler = get_handler },
        { .uri = "/api/settings", .method = HTTP_POST, .handler = post_handler },
    };

    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 6144;
    ESP_ERROR_CHECK(httpd_start(&server, &config));
    for (int i = 0; i < sizeof(uris) / sizeof(uris[0]); i++) {
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &uris[i]));
    }
    return server;
}

esp_err_t provisioning_run(settings_t *settings)
{
    char name[33];
    current = settings;
    saved = xSemaphoreCreateBinary();

    start_access_point(name, sizeof(name));
    httpd_handle_t server = start_server();
    ESP_LOGI(TAG, "Connect to the network %s (password: %s) and open http://192.168.4.1",
             name, CONFIG_DOORBELL_SETUP_PASSWORD);
    screen_show("Wi-Fi setup", name, CONFIG_DOORBELL_SETUP_PASSWORD, "192.168.4.1");

    esp_err_t err = ESP_ERR_TIMEOUT;
    if (xSemaphoreTake(saved, pdMS_TO_TICKS(TIMEOUT_MS)) == pdTRUE) {
        err = ESP_OK;
        screen_show("Settings saved", NULL, NULL, NULL);
        vTaskDelay(pdMS_TO_TICKS(2000));    // Time for the answer to reach the browser
    }
    httpd_stop(server);
    esp_wifi_stop();
    return err;
}
