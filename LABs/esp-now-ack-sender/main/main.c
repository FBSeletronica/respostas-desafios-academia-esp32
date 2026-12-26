/******************************************************************************
* LAB - ESP-NOW with Confirmation: Sender
* Sends the LED command and waits for the confirmation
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

#define BUTTON_PIN 2
#define ACK_LED_PIN 13

#define ACK_TIMEOUT_MS 500
#define MESSAGE_SIZE 20

static const char *TAG = "ESP-NOW SENDER";

//change this to the MAC address shown in the log of the receiver
static uint8_t receiver_mac[ESP_NOW_ETH_ALEN] = {0x34, 0xB4, 0x72, 0x6B, 0xD4, 0xB2};

static QueueHandle_t ack_queue;

//runs in the WiFi task: only copies the message to the queue
static void recv_cb(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    char message[MESSAGE_SIZE] = {0};

    if (memcmp(info->src_addr, receiver_mac, ESP_NOW_ETH_ALEN) != 0 || len >= MESSAGE_SIZE)
    {
        return;                                     //not from our receiver
    }
    memcpy(message, data, len);
    xQueueSend(ack_queue, message, 0);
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

static void send_command(bool led_on)
{
    const char *command = led_on ? "LED ON" : "LED OFF";
    char ack[MESSAGE_SIZE];

    xQueueReset(ack_queue);                         //discards a late confirmation
    gpio_set_level(ACK_LED_PIN, 0);

    ESP_LOGI(TAG, "Sending: %s", command);
    esp_err_t err = esp_now_send(receiver_mac, (const uint8_t *)command, strlen(command));
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Error sending: %s", esp_err_to_name(err));
        return;
    }

    if (xQueueReceive(ack_queue, ack, pdMS_TO_TICKS(ACK_TIMEOUT_MS)) == pdTRUE)
    {
        ESP_LOGI(TAG, "Confirmation received: %s", ack);
        gpio_set_level(ACK_LED_PIN, 1);             //short flash
        vTaskDelay(pdMS_TO_TICKS(200));
        gpio_set_level(ACK_LED_PIN, 0);
    }
    else
    {
        ESP_LOGE(TAG, "No confirmation from " MACSTR, MAC2STR(receiver_mac));
    }
}

void app_main(void)
{
    gpio_reset_pin(ACK_LED_PIN);
    gpio_set_direction(ACK_LED_PIN, GPIO_MODE_OUTPUT);
    gpio_reset_pin(BUTTON_PIN);
    gpio_set_direction(BUTTON_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(BUTTON_PIN, GPIO_PULLUP_ONLY);

    ack_queue = xQueueCreate(4, MESSAGE_SIZE);      //created before the callback is registered
    espnow_init();

    esp_now_peer_info_t peer = {0};
    memcpy(peer.peer_addr, receiver_mac, ESP_NOW_ETH_ALEN);
    ESP_ERROR_CHECK(esp_now_add_peer(&peer));

    ESP_LOGI(TAG, "Press the button on GPIO%d", BUTTON_PIN);

    bool led_on = false;
    int last_level = 1;                             //1 = released, because of the pull-up
    while (true)
    {
        int level = gpio_get_level(BUTTON_PIN);
        if (level != last_level)
        {
            last_level = level;
            if (level == 0)
            {
                led_on = !led_on;
                send_command(led_on);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(50));              //also filters the bounce of the button
    }
}
