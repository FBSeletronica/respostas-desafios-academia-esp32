/******************************************************************************
* Challenge 7 - Battery Data Logger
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
#include <inttypes.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_wifi.h"
#include "mqtt_client.h"

#include "uplink.h"

#define WIFI_TIMEOUT_MS     15000
#define TIME_TIMEOUT_MS     10000
#define MQTT_TIMEOUT_MS     10000

#define SAMPLES_PER_MESSAGE 10
#define SAMPLE_TEXT_SIZE    80      // Longest text of one reading

#define WIFI_CONNECTED_BIT  BIT0
#define MQTT_CONNECTED_BIT  BIT1
#define MQTT_PUBLISHED_BIT  BIT2

static const char *TAG = "uplink";

static EventGroupHandle_t events;
static esp_netif_t *netif;
static esp_mqtt_client_handle_t mqtt;
static volatile bool wifi_running;
static volatile int last_published_id;

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED)) {
        xEventGroupClearBits(events, WIFI_CONNECTED_BIT);
        if (wifi_running) {
            esp_wifi_connect();     // Tries again until the timeout
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(events, WIFI_CONNECTED_BIT);
    }
}

static void mqtt_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    esp_mqtt_event_handle_t event = data;
    if (id == MQTT_EVENT_CONNECTED) {
        xEventGroupSetBits(events, MQTT_CONNECTED_BIT);
    } else if (id == MQTT_EVENT_DISCONNECTED) {
        xEventGroupClearBits(events, MQTT_CONNECTED_BIT);
    } else if (id == MQTT_EVENT_PUBLISHED) {
        last_published_id = event->msg_id;
        xEventGroupSetBits(events, MQTT_PUBLISHED_BIT);
    }
}

static bool wait_for(EventBits_t bit, int timeout_ms)
{
    return xEventGroupWaitBits(events, bit, pdFALSE, pdTRUE, pdMS_TO_TICKS(timeout_ms)) & bit;
}

/* Done only once per boot. After a deep sleep, everything starts again */
static void init_once(void)
{
    if (events != NULL) {
        return;
    }
    events = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    netif = esp_netif_create_default_wifi_sta();
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL));

    wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init_config));

    wifi_config_t config = {
        .sta = {
            .ssid = CONFIG_LOGGER_WIFI_SSID,
            .password = CONFIG_LOGGER_WIFI_PASSWORD,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
}

esp_err_t uplink_connect(void)
{
    init_once();
    xEventGroupClearBits(events, WIFI_CONNECTED_BIT | MQTT_CONNECTED_BIT | MQTT_PUBLISHED_BIT);

    wifi_running = true;
    ESP_ERROR_CHECK(esp_wifi_start());
    if (!wait_for(WIFI_CONNECTED_BIT, WIFI_TIMEOUT_MS)) {
        ESP_LOGW(TAG, "No Wi-Fi");
        return ESP_ERR_TIMEOUT;
    }

    esp_sntp_config_t sntp_config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    ESP_ERROR_CHECK(esp_netif_sntp_init(&sntp_config));
    if (esp_netif_sntp_sync_wait(pdMS_TO_TICKS(TIME_TIMEOUT_MS)) != ESP_OK) {
        ESP_LOGW(TAG, "Time not updated");
    }
    esp_netif_sntp_deinit();

    esp_mqtt_client_config_t mqtt_config = {
        .broker.address.uri = CONFIG_LOGGER_BROKER_URL,
    };
    mqtt = esp_mqtt_client_init(&mqtt_config);
    if (mqtt == NULL) {
        return ESP_FAIL;
    }
    esp_mqtt_client_register_event(mqtt, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    esp_mqtt_client_start(mqtt);
    if (!wait_for(MQTT_CONNECTED_BIT, MQTT_TIMEOUT_MS)) {
        ESP_LOGW(TAG, "No connection to the broker");
        return ESP_ERR_TIMEOUT;
    }
    return ESP_OK;
}

/* Example: {"samples":[{"time":1767225600,"light_mv":1200,"temp":27.5}]} */
static esp_err_t send_message(const sample_t *samples, size_t count)
{
    static char text[SAMPLES_PER_MESSAGE * SAMPLE_TEXT_SIZE + 20];
    int length = snprintf(text, sizeof(text), "{\"samples\":[");
    for (size_t i = 0; i < count; i++) {
        length += snprintf(text + length, sizeof(text) - length,
                           "%s{\"time\":%" PRId64 ",\"light_mv\":%" PRId32 ",\"temp\":%.1f}",
                           i ? "," : "", samples[i].time, samples[i].light_mv, samples[i].temperature / 10.0);
    }
    length += snprintf(text + length, sizeof(text) - length, "]}");

    /* QoS 1: the broker confirms each message */
    xEventGroupClearBits(events, MQTT_PUBLISHED_BIT);
    int id = esp_mqtt_client_publish(mqtt, CONFIG_LOGGER_TOPIC, text, length, 1, 0);
    if (id < 0 || !wait_for(MQTT_PUBLISHED_BIT, MQTT_TIMEOUT_MS) || last_published_id != id) {
        ESP_LOGW(TAG, "Message not confirmed");
        return ESP_FAIL;
    }
    return ESP_OK;
}

esp_err_t uplink_send(const sample_t *samples, size_t count)
{
    for (size_t i = 0; i < count; i += SAMPLES_PER_MESSAGE) {
        size_t part = count - i < SAMPLES_PER_MESSAGE ? count - i : SAMPLES_PER_MESSAGE;
        esp_err_t err = send_message(&samples[i], part);
        if (err != ESP_OK) {
            return err;
        }
    }
    return ESP_OK;
}

void uplink_disconnect(void)
{
    if (mqtt != NULL) {
        esp_mqtt_client_stop(mqtt);
        esp_mqtt_client_destroy(mqtt);
        mqtt = NULL;
    }
    wifi_running = false;
    esp_wifi_stop();
}
