/******************************************************************************
* Challenge 4 - Smart Doorbell
* Rings, notifies and goes back to sleep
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
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_attr.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "nvs_flash.h"

#include "light.h"
#include "notifier.h"
#include "provisioning.h"
#include "screen.h"
#include "settings.h"
#include "sound.h"

#define DOORBELL_BUTTON     GPIO_NUM_2      // Also wakes the board from the deep sleep
#define SETUP_BUTTON        GPIO_NUM_3      // Hold it and press the doorbell to open the setup

#define SOUND_DONE_BIT      BIT0
#define LIGHT_DONE_BIT      BIT1
#define NOTIFIER_DONE_BIT   BIT2
#define ALL_DONE_BITS       (SOUND_DONE_BIT | LIGHT_DONE_BIT | NOTIFIER_DONE_BIT)

static const char *TAG = "doorbell";

static RTC_DATA_ATTR uint32_t ring_count;   // The RTC memory is kept during the deep sleep

static settings_t settings;
static EventGroupHandle_t events;
static esp_err_t notifier_result;

static void sound_task(void *arg)
{
    if (sound_play() != ESP_OK) {
        ESP_LOGE(TAG, "The sound was not played");
    }
    xEventGroupSetBits(events, SOUND_DONE_BIT);
    vTaskDelete(NULL);
}

static void light_task(void *arg)
{
    light_effect();
    xEventGroupSetBits(events, LIGHT_DONE_BIT);
    vTaskDelete(NULL);
}

static void notifier_task(void *arg)
{
    notifier_result = notifier_send(&settings, ring_count);
    xEventGroupSetBits(events, NOTIFIER_DONE_BIT);
    vTaskDelete(NULL);
}

/* Everything happens at the same time: the visitor does not wait for the Wi-Fi to hear the sound */
static void ring(void)
{
    ring_count++;
    ESP_LOGI(TAG, "Ring %" PRIu32, ring_count);

    xEventGroupClearBits(events, ALL_DONE_BITS);
    xTaskCreate(sound_task, "sound", 4096, NULL, 6, NULL);
    xTaskCreate(light_task, "light", 3072, NULL, 5, NULL);
    xTaskCreate(notifier_task, "notifier", 6144, NULL, 4, NULL);
    screen_show("Doorbell rang!", "Calling...", NULL, NULL);

    xEventGroupWaitBits(events, ALL_DONE_BITS, pdFALSE, pdTRUE, portMAX_DELAY);
    screen_show("Doorbell rang!", notifier_result == ESP_OK ? "Notified" : "Not notified", NULL, NULL);
    vTaskDelay(pdMS_TO_TICKS(3000));
    screen_off();
}

static void init_button(gpio_num_t pin)
{
    rtc_gpio_deinit(pin);                   // Back to a normal GPIO after the deep sleep
    gpio_config_t config = {
        .pin_bit_mask = 1ULL << pin,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&config));
}

static bool is_pressed(gpio_num_t pin)
{
    return gpio_get_level(pin) == 0;
}

/* With the button still pressed, the board would ring again */
static void wait_release(void)
{
    while (is_pressed(DOORBELL_BUTTON)) {
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    vTaskDelay(pdMS_TO_TICKS(50));          // Bounce of the button
}

static void run_setup(void)
{
    esp_err_t err = provisioning_run(&settings);
    ESP_LOGI(TAG, "%s", err == ESP_OK ? "Setup finished" : "Setup closed: no answer in 5 minutes");
    screen_off();
}

#if CONFIG_DOORBELL_STAY_AWAKE

static void test_mode(void)
{
    while (true) {
        ESP_LOGI(TAG, "Ready. Doorbell: GPIO%d. Setup: hold GPIO%d and press the doorbell",
                 DOORBELL_BUTTON, SETUP_BUTTON);
        while (!is_pressed(DOORBELL_BUTTON)) {
            vTaskDelay(pdMS_TO_TICKS(20));
        }
        if (is_pressed(SETUP_BUTTON)) {
            /* The Wi-Fi may already be in use: open the setup in a new start */
            ring_count = 0;
            nvs_handle_t nvs;
            ESP_ERROR_CHECK(nvs_open("doorbell", NVS_READWRITE, &nvs));
            ESP_ERROR_CHECK(nvs_set_u8(nvs, "setup", 1));
            ESP_ERROR_CHECK(nvs_commit(nvs));
            nvs_close(nvs);
            esp_restart();
        }
        ring();
        wait_release();
    }
}

/* Reads and clears the request made in test_mode */
static bool setup_requested(void)
{
    uint8_t request = 0;
    nvs_handle_t nvs;
    if (nvs_open("doorbell", NVS_READWRITE, &nvs) == ESP_OK) {
        if (nvs_get_u8(nvs, "setup", &request) == ESP_OK && request) {
            nvs_set_u8(nvs, "setup", 0);
            nvs_commit(nvs);
        }
        nvs_close(nvs);
    }
    return request;
}

#else

static bool woke_by_button(void)
{
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)
    return esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_EXT0);
#else
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0;
#endif
}

static void deep_sleep(void)
{
    wait_release();
    ESP_ERROR_CHECK(esp_sleep_enable_ext0_wakeup(DOORBELL_BUTTON, 0));
    ESP_ERROR_CHECK(rtc_gpio_pullup_en(DOORBELL_BUTTON));
    ESP_ERROR_CHECK(rtc_gpio_pulldown_dis(DOORBELL_BUTTON));
    ESP_ERROR_CHECK(esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON));   // Keeps the pull-up
    ESP_LOGI(TAG, "Sleeping");
    esp_deep_sleep_start();
}

#endif

void app_main(void)
{
    init_button(DOORBELL_BUTTON);
    init_button(SETUP_BUTTON);
    vTaskDelay(pdMS_TO_TICKS(10));          // Time for the pull-ups to work

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    settings_load(&settings);
    events = xEventGroupCreate();

#if CONFIG_DOORBELL_STAY_AWAKE
    if (setup_requested() || !settings_are_valid(&settings)) {
        run_setup();
        esp_restart();
    }
    test_mode();
#else
    if (!settings_are_valid(&settings) || (woke_by_button() && is_pressed(SETUP_BUTTON))) {
        run_setup();
    } else if (woke_by_button()) {
        ring();
    } else {
        screen_show("Doorbell ready", NULL, NULL, NULL);    // Power on or RESET
        vTaskDelay(pdMS_TO_TICKS(2000));
        screen_off();
    }
    deep_sleep();
#endif
}
