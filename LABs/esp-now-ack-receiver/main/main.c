/******************************************************************************
* LAB - ESP-NOW with Confirmation: Receiver
* Controls the LED and sends a confirmation to the sender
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
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "esp_mac.h"
#include "esp_log.h"

#define LED_PIN 14
#define MESSAGE_SIZE 20

static const char *TAG = "ESP-NOW RECEIVER";

typedef struct {
    uint8_t mac[ESP_NOW_ETH_ALEN];                  //who sent the message
    char text[MESSAGE_SIZE];
} message_t;

static QueueHandle_t message_queue;

//runs in the WiFi task: only copies the message to the queue
static void recv_cb(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    message_t message = {0};

    if (len >= MESSAGE_SIZE)
    {
        return;
    }
    memcpy(message.mac, info->src_addr, ESP_NOW_ETH_ALEN);
    memcpy(message.text, data, len);
    xQueueSend(message_queue, &message, 0);
}

static void espnow_init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_recv_cb(recv_cb));
}

static void send_ack(const uint8_t *mac, const char *text)
{
    //to answer, the sender has to be registered as a peer
    if (!esp_now_is_peer_exist(mac))
    {
        esp_now_peer_info_t peer = {0};
        memcpy(peer.peer_addr, mac, ESP_NOW_ETH_ALEN);
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_now_add_peer(&peer));
    }

    esp_err_t err = esp_now_send(mac, (const uint8_t *)text, strlen(text));
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Error sending the confirmation: %s", esp_err_to_name(err));
    }
}

void app_main(void)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    message_queue = xQueueCreate(8, sizeof(message_t));     //created before the callback is registered
    espnow_init();

    uint8_t mac[ESP_NOW_ETH_ALEN];
    ESP_ERROR_CHECK(esp_read_mac(mac, ESP_MAC_WIFI_STA));

    message_t message;
    while (true)
    {
        if (xQueueReceive(message_queue, &message, pdMS_TO_TICKS(5000)) != pdTRUE)
        {
            ESP_LOGI(TAG, "Waiting. MAC address of this board: " MACSTR, MAC2STR(mac));
            continue;
        }

        ESP_LOGI(TAG, "Message from " MACSTR ": %s", MAC2STR(message.mac), message.text);
        if (strcmp(message.text, "LED ON") == 0)
        {
            gpio_set_level(LED_PIN, 1);
            send_ack(message.mac, "ACK LED ON");
        }
        else if (strcmp(message.text, "LED OFF") == 0)
        {
            gpio_set_level(LED_PIN, 0);
            send_ack(message.mac, "ACK LED OFF");
        }
    }
}
