/*
    Node ESP-NOW que envia mensagens quando o botão é pressionado.
    Este nó deve ser configurado como um dispositivo ESP-NOW no modo STA.
    O nó envia uma mensagem ao gateway quando o botão é pressionado.
    O gateway deve estar configurado para receber mensagens ESP-NOW.

    Configure o MAC do gateway e o canal no menuconfig.
    No menuconfig, este nó também pode ser um sensor de presença.

    Autor: Fábio Souza
    Data: 02/06/2025

*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "nvs_flash.h"

#include "common.h"

#define BUTTON_GPIO         CONFIG_INPUT_GPIO
#define DEBOUNCE_DELAY_MS   50
#define TAG                 "espnow_node_button"

// Lê o MAC do gateway configurado no menuconfig
static uint8_t gateway_mac[6];

static void load_gateway_mac(void)
{
    if (sscanf(CONFIG_GATEWAY_MAC, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
               &gateway_mac[0], &gateway_mac[1], &gateway_mac[2],
               &gateway_mac[3], &gateway_mac[4], &gateway_mac[5]) != 6) {
        ESP_LOGE(TAG, "MAC do gateway inválido. Confira o menuconfig.");
        abort();
    }
}

// Callback de envio
static void send_cb(const esp_now_send_info_t *tx_info, esp_now_send_status_t status)
{
    const uint8_t *mac_addr = tx_info->des_addr;
    ESP_LOGI("SEND_CB", "Status envio para %02X:%02X:%02X:%02X:%02X:%02X: %s",
             mac_addr[0], mac_addr[1], mac_addr[2],
             mac_addr[3], mac_addr[4], mac_addr[5],
             status == ESP_NOW_SEND_SUCCESS ? "SUCESSO" : "FALHA");
}

// Envia uma mensagem ao gateway
static void send_message(device_type_t type, uint8_t command)
{
    espnow_message_t msg = {
        .type = type,
        .id = CONFIG_NODE_ID,
        .command = command,
        .timestamp = (uint32_t)(esp_timer_get_time() / 1000)
    };

    esp_err_t err = esp_now_send(gateway_mac, (uint8_t*)&msg, sizeof(msg));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Erro ao enviar ESP-NOW: %s", esp_err_to_name(err));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Inicializando nó ESP-NOW (BOTÃO)");

    load_gateway_mac();

    // Inicializa NVS
    ESP_ERROR_CHECK(nvs_flash_init());

    // Inicializa Wi-Fi em modo station
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_ERROR_CHECK(esp_wifi_set_channel(CONFIG_ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE));

    // Inicializa ESP-NOW
    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(send_cb));

    // Adiciona o gateway como peer
    esp_now_peer_info_t peer = {0};
    memcpy(peer.peer_addr, gateway_mac, 6);
    peer.channel = CONFIG_ESPNOW_CHANNEL;  // O mesmo canal do gateway
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;
    ESP_ERROR_CHECK(esp_now_add_peer(&peer));

    bool exists = esp_now_is_peer_exist(gateway_mac);
    ESP_LOGI(TAG, "Peer %s", exists ? "encontrado" : "NÃO encontrado");

    // Configura a entrada. O botão usa pull-up; o sensor de presença tem saída própria
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
#ifdef CONFIG_NODE_TYPE_BUTTON
        .pull_up_en = GPIO_PULLUP_ENABLE,
#endif
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));

    ESP_LOGI(TAG, "Entrada monitorada no GPIO %d", BUTTON_GPIO);

    bool last_state = gpio_get_level(BUTTON_GPIO);

    while (1) {
        bool current_state = gpio_get_level(BUTTON_GPIO);

        if (current_state != last_state) {
            last_state = current_state;

#ifdef CONFIG_NODE_TYPE_BUTTON
            // Botão: envia só ao apertar (nível baixo)
            if (!current_state) {
                ESP_LOGI(TAG, "Botão pressionado!");
                send_message(DEVICE_TYPE_BUTTON, 1);
            }
#else
            // Sensor de presença: envia 1 com movimento e 0 sem movimento
            ESP_LOGI(TAG, "%s", current_state ? "Movimento detectado!" : "Sem movimento");
            send_message(DEVICE_TYPE_MOTION_SENSOR, current_state);
#endif
            // Debounce
            vTaskDelay(pdMS_TO_TICKS(DEBOUNCE_DELAY_MS));
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
