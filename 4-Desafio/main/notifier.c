/******************************************************************************
* Challenge 4 - Smart Doorbell
* Wi-Fi, time and MQTT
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
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "cJSON.h"
#include "esp_attr.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_wifi.h"
#include "mqtt_client.h"

#include "notifier.h"

#define WIFI_TIMEOUT_MS     15000
#define TIME_TIMEOUT_MS     5000
#define MQTT_TIMEOUT_MS     10000

#define SYNC_INTERVAL_S     (24 * 60 * 60)  // The clock keeps running in deep sleep, but it drifts

#define WIFI_CONNECTED_BIT  BIT0
#define MQTT_CONNECTED_BIT  BIT1
#define MQTT_PUBLISHED_BIT  BIT2

static const char *TAG = "notifier";

static RTC_DATA_ATTR time_t last_sync;      // 0 = the clock was never set

static EventGroupHandle_t events;
static volatile bool wifi_running;

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED)) {
        xEventGroupClearBits(events, WIFI_CONNECTED_BIT);
        if (wifi_running) {
            esp_wifi_connect();             // Tries again until the timeout
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(events, WIFI_CONNECTED_BIT);
    }
}

static void mqtt_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (id == MQTT_EVENT_CONNECTED) {
        xEventGroupSetBits(events, MQTT_CONNECTED_BIT);
    } else if (id == MQTT_EVENT_PUBLISHED) {
        xEventGroupSetBits(events, MQTT_PUBLISHED_BIT);
    }
}

static bool wait_for(EventBits_t bit, int timeout_ms)
{
    return xEventGroupWaitBits(events, bit, pdFALSE, pdTRUE, pdMS_TO_TICKS(timeout_ms)) & bit;
}

/* Done only once per boot. After a deep sleep, everything starts again */
static void init_once(const settings_t *settings)
{
    if (events != NULL) {
        return;
    }
    events = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL));

    wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init_config));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));    // The settings are already in the NVS

    wifi_config_t config = {0};
    memcpy(config.sta.ssid, settings->ssid, strlen(settings->ssid));
    memcpy(config.sta.password, settings->password, strnlen(settings->password, sizeof(config.sta.password)));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
}

static void update_clock(void)
{
    time_t now = time(NULL);
    if (last_sync != 0 && now - last_sync < SYNC_INTERVAL_S) {
        return;
    }
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    if (esp_netif_sntp_init(&config) != ESP_OK) {
        return;
    }
    if (esp_netif_sntp_sync_wait(pdMS_TO_TICKS(TIME_TIMEOUT_MS)) == ESP_OK) {
        last_sync = time(NULL);
    } else {
        ESP_LOGW(TAG, "Time not updated");
    }
    esp_netif_sntp_deinit();
}

/* Example: {"device":"Front door","event":"ring","count":3,"time":1767225600} */
static char *create_message(const settings_t *settings, uint32_t ring_count)
{
    cJSON *json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "device", settings->device);
    cJSON_AddStringToObject(json, "event", "ring");
    cJSON_AddNumberToObject(json, "count", ring_count);
    if (last_sync != 0) {
        cJSON_AddNumberToObject(json, "time", (double)time(NULL));
    }
    char *text = cJSON_PrintUnformatted(json);
    cJSON_Delete(json);
    return text;
}

static esp_err_t publish(const settings_t *settings, uint32_t ring_count)
{
    esp_mqtt_client_config_t config = {
        .broker.address.uri = settings->broker,
    };
    esp_mqtt_client_handle_t mqtt = esp_mqtt_client_init(&config);
    if (mqtt == NULL) {
        return ESP_FAIL;
    }
    esp_mqtt_client_register_event(mqtt, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);

    esp_err_t err = esp_mqtt_client_start(mqtt);
    if (err == ESP_OK && !wait_for(MQTT_CONNECTED_BIT, MQTT_TIMEOUT_MS)) {
        ESP_LOGW(TAG, "No connection to the broker");
        err = ESP_ERR_TIMEOUT;
    }
    if (err == ESP_OK) {
        /* QoS 1: the broker confirms the message */
        char *message = create_message(settings, ring_count);
        if (message == NULL || esp_mqtt_client_publish(mqtt, settings->topic, message, 0, 1, 0) < 0
                || !wait_for(MQTT_PUBLISHED_BIT, MQTT_TIMEOUT_MS)) {
            ESP_LOGW(TAG, "Message not confirmed");
            err = ESP_FAIL;
        } else {
            ESP_LOGI(TAG, "%s: %s", settings->topic, message);
        }
        cJSON_free(message);
    }
    esp_mqtt_client_stop(mqtt);
    esp_mqtt_client_destroy(mqtt);
    return err;
}

esp_err_t notifier_send(const settings_t *settings, uint32_t ring_count)
{
    init_once(settings);
    xEventGroupClearBits(events, WIFI_CONNECTED_BIT | MQTT_CONNECTED_BIT | MQTT_PUBLISHED_BIT);

    wifi_running = true;
    esp_err_t err = esp_wifi_start();
    if (err == ESP_OK && !wait_for(WIFI_CONNECTED_BIT, WIFI_TIMEOUT_MS)) {
        ESP_LOGW(TAG, "No Wi-Fi");
        err = ESP_ERR_TIMEOUT;
    }
    if (err == ESP_OK) {
        update_clock();
        err = publish(settings, ring_count);
    }
    wifi_running = false;
    esp_wifi_stop();
    return err;
}
