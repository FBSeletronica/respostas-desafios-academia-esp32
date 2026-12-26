/******************************************************************************
* LAB - LED Control and State with MQTT
* Controls the LED by MQTT and publishes its state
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
#include <string.h>
#include "driver/gpio.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "sdkconfig.h"
#include "wifi.h"

#define LED_PIN         12

#define BASE_TOPIC      "academia-esp32/" CONFIG_DEVICE_NAME
#define TOPIC_LED_SET   BASE_TOPIC "/led/set"
#define TOPIC_LED_STATE BASE_TOPIC "/led/state"
#define TOPIC_STATUS    BASE_TOPIC "/status"

#define QOS_1           1
#define RETAIN          1

static const char *TAG = "MQTT LED";

static bool led_on = false;

static void publish_led_state(esp_mqtt_client_handle_t client)
{
    //length 0: the library calculates it
    esp_mqtt_client_publish(client, TOPIC_LED_STATE, led_on ? "ON" : "OFF", 0, QOS_1, RETAIN);
}

//the topic and the data do not end with a null character, so the length is also compared
static bool is_equal(const char *data, int length, const char *text)
{
    return length == strlen(text) && memcmp(data, text, length) == 0;
}

static void handle_message(esp_mqtt_event_handle_t event)
{
    if (!is_equal(event->topic, event->topic_len, TOPIC_LED_SET))
    {
        return;
    }

    if (is_equal(event->data, event->data_len, "ON"))
    {
        led_on = true;
    }
    else if (is_equal(event->data, event->data_len, "OFF"))
    {
        led_on = false;
    }
    else
    {
        ESP_LOGW(TAG, "Invalid command: %.*s", event->data_len, event->data);
        return;
    }

    gpio_set_level(LED_PIN, led_on);
    ESP_LOGI(TAG, "LED %s", led_on ? "ON" : "OFF");
    publish_led_state(event->client);
}

static void mqtt_event_handler(void *arg, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;

    switch ((esp_mqtt_event_id_t)event_id)
    {
        case MQTT_EVENT_CONNECTED:
            //also happens after each reconnection, so the subscription is always made again
            ESP_LOGI(TAG, "Connected to the broker");
            esp_mqtt_client_subscribe(event->client, TOPIC_LED_SET, QOS_1);
            esp_mqtt_client_publish(event->client, TOPIC_STATUS, "online", 0, QOS_1, RETAIN);
            publish_led_state(event->client);
            break;

        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGW(TAG, "Disconnected from the broker");
            break;

        case MQTT_EVENT_DATA:
            handle_message(event);
            break;

        default:
            break;
    }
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

    wifi_connect();

    esp_mqtt_client_config_t config = {
        .broker.address.uri = CONFIG_BROKER_URL,
        .session.keepalive = 15,                    //the broker notices the loss of the board in about 25 seconds
        .session.last_will = {
            .topic = TOPIC_STATUS,
            .msg = "offline",
            .qos = QOS_1,
            .retain = RETAIN,
        },
    };
    esp_mqtt_client_handle_t client = esp_mqtt_client_init(&config);
    ESP_ERROR_CHECK(esp_mqtt_client_register_event(client, MQTT_EVENT_ANY, mqtt_event_handler, NULL));
    ESP_ERROR_CHECK(esp_mqtt_client_start(client));

    ESP_LOGI(TAG, "Topics: %s, %s, %s", TOPIC_LED_SET, TOPIC_LED_STATE, TOPIC_STATUS);
}
