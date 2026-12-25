#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "button_manager.h"
#include "buzzer_manager.h"
#include "display_manager.h"
#include "alarm_manager.h"
#include "ntp_manager.h"
#include "wifi_manager.h"
#include "nvs_storage.h"
#include "web_server.h"
#include "esp_spiffs.h"
#include "esp_log.h"
#include "alarm_audio_manager.h"
#include "led_rgb.h"
#include "event_log.h"

static const char *TAG = "MAIN";

void init_spiffs(void)
{
    esp_vfs_spiffs_conf_t conf = {
        .base_path = "/spiffs",
        .partition_label = NULL,
        .max_files = 5,
        .format_if_mount_failed = true
    };

    esp_err_t ret = esp_vfs_spiffs_register(&conf);

    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGE(TAG, "Falha ao montar ou formatar o SPIFFS");
        } else if (ret == ESP_ERR_NOT_FOUND) {
            ESP_LOGE(TAG, "Partição SPIFFS não encontrada");
        } else {
            ESP_LOGE(TAG, "Falha ao inicializar SPIFFS (%s)", esp_err_to_name(ret));
        }
    } else {
        size_t total = 0, used = 0;
        esp_spiffs_info(NULL, &total, &used);
        ESP_LOGI(TAG, "SPIFFS montado: Total: %d, Usado: %d", total, used);
    }
}

static void on_wifi_connected(void)
{
    // Este callback também é chamado nas reconexões
    static bool started = false;
    if (started) {
        return;
    }
    started = true;

    ESP_LOGI(TAG, "Wi-Fi conectado! Sincronizando NTP...");
    ntp_manager_start();    // Sincroniza NTP
    web_server_start();     // Inicia o Web Server
}

void app_main(void)
{
    // Inicialização dos módulos

    ESP_LOGI(TAG, "Inicializando armazenamento NVS...");
    nvs_storage_init();

    ESP_LOGI(TAG, "Inicializando SPIFFS...");
    init_spiffs();
    led_rgb_init();

    ESP_LOGI(TAG, "Inicializando Botões...");
    button_manager_init();

    ESP_LOGI(TAG, "Inicializando Buzzer...");
    buzzer_manager_init();

    ESP_LOGI(TAG, "Inicializando Alarm Manager...");
    alarm_manager_init();

    ESP_LOGI(TAG, "Inicializando alarm_audio_manager...");
    alarm_audio_manager_init();

    ESP_LOGI(TAG, "Inicializando Display Manager...");
    display_manager_init();

    ESP_LOGI(TAG, "Inicializando Wi-Fi Manager...");
    wifi_manager_init(on_wifi_connected);

    // Registra botões da Franzininho WiFi LAB01
    button_manager_add_button(GPIO_NUM_7, BUTTON_PULL_UP, NULL); // BT_UP
    button_manager_add_button(GPIO_NUM_6, BUTTON_PULL_UP, NULL); // BT_LEFT
    button_manager_add_button(GPIO_NUM_5, BUTTON_PULL_UP, NULL); // BT_RIGHT
    button_manager_add_button(GPIO_NUM_4, BUTTON_PULL_UP, NULL); // BT_DOWN
    button_manager_add_button(GPIO_NUM_3, BUTTON_PULL_UP, NULL); // BT_B
    button_manager_add_button(GPIO_NUM_2, BUTTON_PULL_UP, NULL); // BT_A

    while (1) {

       
        display_manager_update();

        // Emergência: BT_B (GPIO_NUM_3)
        if (button_manager_was_pressed(GPIO_NUM_3)) {
            display_manager_set_screen(SCREEN_EMERGENCY);
            event_log_add("Emergência");
            led_rgb_set_color(255, 0, 0);
            alarm_audio_manager_play(ALARM_AUDIO_TYPE_EMERGENCY);
            buzzer_manager_play(BUZZER_MELODY_ALARM, 1000);
            vTaskDelay(pdMS_TO_TICKS(100)); // debounce
            continue;
        }

        screen_t screen = display_manager_get_screen();

        switch (screen) {
            case SCREEN_MAIN:
                if (button_manager_was_pressed(GPIO_NUM_2)) {  // BT_A = ENTER
                    display_manager_set_screen(SCREEN_MENU);
                    buzzer_manager_play(BUZZER_MELODY_BEEP, 100);
                }
                if (button_manager_was_pressed(GPIO_NUM_5)) { // BT_RIGHT = liga/desliga alarmes
                    alarm_manager_set_enabled(!alarm_manager_is_enabled());
                    buzzer_manager_play(BUZZER_MELODY_BEEP, 100);
                }
                break;

            case SCREEN_MENU:
                if (button_manager_was_pressed(GPIO_NUM_4)) { // BT_DOWN
                    display_manager_next_menu();
                    buzzer_manager_play(BUZZER_MELODY_BEEP, 100);
                }
                if (button_manager_was_pressed(GPIO_NUM_7)) { // BT_UP
                    display_manager_prev_menu();
                    buzzer_manager_play(BUZZER_MELODY_BEEP, 100);
                }
                if (button_manager_was_pressed(GPIO_NUM_2)) { // BT_A = ENTER
                    if (display_manager_get_menu_index() == 0) {
                        display_manager_set_screen(SCREEN_ALARMS);
                    } else {
                        display_manager_set_screen(SCREEN_MAIN);
                    }
                    buzzer_manager_play(BUZZER_MELODY_BEEP, 100);
                }
                if (button_manager_was_pressed(GPIO_NUM_6)) { // BT_LEFT = VOLTAR
                    display_manager_set_screen(SCREEN_MAIN);
                    buzzer_manager_play(BUZZER_MELODY_BEEP, 100);
                }
                break;

            case SCREEN_ALARMS:
                if (button_manager_was_pressed(GPIO_NUM_4)) { // BT_DOWN
                    display_manager_next_alarm();
                    buzzer_manager_play(BUZZER_MELODY_BEEP, 100);
                }
                if (button_manager_was_pressed(GPIO_NUM_7)) { // BT_UP
                    display_manager_prev_alarm();
                    buzzer_manager_play(BUZZER_MELODY_BEEP, 100);
                }
                if (button_manager_was_pressed(GPIO_NUM_2) || button_manager_was_pressed(GPIO_NUM_6)) {
                    display_manager_set_screen(SCREEN_MENU);
                    buzzer_manager_play(BUZZER_MELODY_BEEP, 100);
                }
                break;

            case SCREEN_EMERGENCY:
                if (button_manager_was_pressed(GPIO_NUM_2) || button_manager_was_pressed(GPIO_NUM_6)) {
                    display_manager_set_screen(SCREEN_MAIN);
                    alarm_audio_manager_stop();
                    led_rgb_set_color(0, 0, 0);
                    buzzer_manager_play(BUZZER_MELODY_BEEP, 100);
                }
                break;

            default:
                break;
        }

        vTaskDelay(pdMS_TO_TICKS(50)); // Loop interval
    }
}
