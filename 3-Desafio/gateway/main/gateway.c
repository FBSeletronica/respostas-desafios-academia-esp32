/*
    Gateway principal para gerenciar dispositivos IoT via ESP-NOW e MQTT.

    Este código é responsável por receber mensagens de dispositivos via ESP-NOW,
    registrar novos dispositivos, e encaminhar comandos via MQTT para dispositivos controláveis.

    Autor: Fábio Souza
    Data: 02/06/2025
*/

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "wifi_manager.h"
#include "mqtt_manager.h"
#include "espnow_manager.h"
#include "device_registry.h" 
#include "common.h"
#include "esp_mac.h"
#include "esp_log.h"
#include "cJSON.h"

static const char *TAG = "gateway_main";

// Estado de cada relé, pelo ID
static bool relay_state[256];

// Assina o tópico de comando de um relé
static void subscribe_relay(const device_info_t *device)
{
    char topic[64];
    snprintf(topic, sizeof(topic), CONFIG_MQTT_BASE_TOPIC "/%d/%d/set", device->type, device->id);
    mqtt_manager_subscribe(topic);
}

// Chamado a cada conexão com o broker: refaz as inscrições
static void on_mqtt_connected(void)
{
    device_info_t device;
    for (size_t i = 0; device_registry_get(i, &device) == STATUS_OK; i++) {
        if (device.type == DEVICE_TYPE_RELAY) {
            subscribe_relay(&device);
        }
    }
}

// Envia um comando ao relé com o ID informado
static void set_relay(uint8_t id, bool on)
{
    device_info_t device;
    if (device_registry_find_by_type_id(DEVICE_TYPE_RELAY, id, &device) != STATUS_OK) {
        ESP_LOGW(TAG, "Relé %d ainda não registrado", id);
        return;
    }

    espnow_message_t message = {
        .type = device.type,
        .id = device.id,
        .command = on,
        .timestamp = 0
    };
    if (espnow_manager_send(device.mac, &message) == ESP_OK) {
        relay_state[id] = on;
    }
}

// callback para receber mensagens ESP-NOW
static void on_espnow_message_received(const uint8_t *mac_addr, const espnow_message_t *message)
{
    char mac_str[18];
    snprintf(mac_str, sizeof(mac_str), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac_addr[0], mac_addr[1], mac_addr[2],
             mac_addr[3], mac_addr[4], mac_addr[5]);

    device_info_t device;

    if (device_registry_find(mac_addr, &device) != STATUS_OK) {
        ESP_LOGW(TAG, "Dispositivo desconhecido: %s. Registrando automaticamente.", mac_str);

        device_info_t new_device = {
            .type = message->type,
            .id = message->id
        };
        memcpy(new_device.mac, mac_addr, 6);

        if (device_registry_add(&new_device) == STATUS_OK) {
            device = new_device;
            ESP_LOGI(TAG, "Dispositivo registrado com sucesso: tipo=%d, id=%d", device.type, device.id);

            espnow_manager_add_peer(mac_addr);

            // Assina o tópico se o dispositivo for controlável
            if (device.type == DEVICE_TYPE_RELAY) {
                subscribe_relay(&device);
            }
        } else {
            ESP_LOGE(TAG, "Falha ao registrar novo dispositivo");
            return;
        }
    }

    // O botão e o sensor controlam o relé que tem o mesmo ID
    if (device.type == DEVICE_TYPE_BUTTON) {
        set_relay(device.id, !relay_state[device.id]);
    } else if (device.type == DEVICE_TYPE_MOTION_SENSOR) {
        set_relay(device.id, message->command);
    } else if (device.type == DEVICE_TYPE_RELAY && message->command == COMMAND_PRESENCE) {
        relay_state[device.id] = false; // O relé acabou de ligar e começa desligado
    }

    // Monta o tópico e a mensagem MQTT
    char topic[64];
    snprintf(topic, sizeof(topic), CONFIG_MQTT_BASE_TOPIC "/%d/%d/event", device.type, device.id);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "mac", mac_str);
    cJSON_AddNumberToObject(root, "command", message->command);
    cJSON_AddNumberToObject(root, "timestamp", message->timestamp);

    char *payload = cJSON_PrintUnformatted(root);
    mqtt_manager_publish(topic, payload);

    ESP_LOGI(TAG, "Publicou evento: %s -> %s", topic, payload);

    cJSON_Delete(root);
    free(payload);
}

// Callback para receber mensagens MQTT
static void on_mqtt_message_received(const char *topic, const char *payload)
{
    ESP_LOGI(TAG, "Comando MQTT recebido: %s -> %s", topic, payload);

    // Aqui o formato esperado é home/<device_type>/<device_id>/set
    int device_type, device_id;
    if (sscanf(topic, CONFIG_MQTT_BASE_TOPIC"/%d/%d/set", &device_type, &device_id) != 2) {
        ESP_LOGW(TAG, "Tópico MQTT não reconhecido: %s", topic);
        return;
    }

    if (device_type != DEVICE_TYPE_RELAY || device_id < 0 || device_id > 255) {
        ESP_LOGW(TAG, "Somente relés recebem comandos");
        return;
    }

    // Parsear o payload (esperado: {"command": 0/1})
    cJSON *root = cJSON_Parse(payload);
    if (!root) {
        ESP_LOGW(TAG, "Falha ao parsear payload MQTT");
        return;
    }

    cJSON *cmd = cJSON_GetObjectItem(root, "command");
    if (!cJSON_IsNumber(cmd)) {
        ESP_LOGW(TAG, "Campo 'command' inválido no payload");
        cJSON_Delete(root);
        return;
    }

    set_relay(device_id, cmd->valueint != 0);

    cJSON_Delete(root);
}

// Função principal
void app_main(void)
{
    ESP_LOGI(TAG, "Inicializando Gateway...");

    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    ESP_LOGI(TAG, "MAC do gateway: %02X:%02X:%02X:%02X:%02X:%02X", 
            mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);


    // Inicializar Wi-Fi (e a NVS)
    wifi_manager_init();

    // Inicializar Registro de Dispositivos
    device_registry_init();

    // Inicializar ESP-NOW e adicionar os dispositivos já registrados
    espnow_manager_init();
    device_info_t device;
    for (size_t i = 0; device_registry_get(i, &device) == STATUS_OK; i++) {
        espnow_manager_add_peer(device.mac);
    }

    // Inicializar MQTT
    mqtt_manager_set_callback(on_mqtt_message_received);
    mqtt_manager_set_connected_callback(on_mqtt_connected);
    mqtt_manager_init();

    // A partir daqui o gateway aceita mensagens dos nós
    espnow_manager_set_receive_callback(on_espnow_message_received);

    // Sinaliza que o gateway está pronto
    ESP_LOGI(TAG, "Gateway pronto!");
}
