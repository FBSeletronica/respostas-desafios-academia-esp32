/******************************************************************************
* Challenge 7 - Battery Data Logger
* Reads the sensors, sleeps between the readings and sends them in batches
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
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "nvs_flash.h"

#include "sensors.h"
#include "storage.h"
#include "uplink.h"

#define BUTTON_GPIO     CONFIG_LOGGER_BUTTON_GPIO
#define VALID_TIME      1700000000  // Before this (Nov/2023), the clock was never set

static const char *TAG = "logger";

/* The RTC memory keeps these variables during the deep sleep */
static RTC_DATA_ATTR sample_t pending[CONFIG_LOGGER_BATCH_SIZE];
static RTC_DATA_ATTR int pending_count;
static RTC_DATA_ATTR uint32_t cycle;

/* Send first what is in the flash, which is older, and then what is in the RTC memory */
static esp_err_t send_all(void)
{
    static sample_t block[10];
    size_t sent = 0;
    size_t count;

    if (storage_mount() == ESP_OK) {
        esp_err_t err = ESP_OK;
        while (err == ESP_OK && (count = storage_read(sent, block, 10)) > 0) {
            err = uplink_send(block, count);
            sent += count;
        }
        if (err == ESP_OK && sent > 0) {
            storage_clear();
            ESP_LOGI(TAG, "%u saved readings sent", (unsigned)sent);
        }
        storage_unmount();
        if (err != ESP_OK) {
            return err;     // The file is kept: some readings may be sent twice, but none is lost
        }
    }
    return uplink_send(pending, pending_count);
}

/* The first readings are made before the clock is set. The clock runs from 0 since
 * the first boot, so the correction is the same for all of them.
 */
static void fix_times(time_t before_sync, int64_t before_sync_us)
{
    time_t now = time(NULL);
    if (now < VALID_TIME || before_sync >= VALID_TIME) {
        return;
    }
    int64_t elapsed = (esp_timer_get_time() - before_sync_us) / 1000000;
    int64_t correction = now - (before_sync + elapsed);
    for (int i = 0; i < pending_count; i++) {
        if (pending[i].time < VALID_TIME) {
            pending[i].time += correction;
        }
    }
}

static void transmit(void)
{
    ESP_LOGI(TAG, "Sending %d readings", pending_count);
    time_t before_sync = time(NULL);
    int64_t before_sync_us = esp_timer_get_time();

    esp_err_t err = uplink_connect();
    fix_times(before_sync, before_sync_us);
    if (err == ESP_OK) {
        err = send_all();
    }
    uplink_disconnect();

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Readings sent");
        pending_count = 0;
        return;
    }

    /* Not sent: free the RTC memory only when it is full */
    if (pending_count == CONFIG_LOGGER_BATCH_SIZE) {
        for (int i = 0; i < pending_count; i++) {
            if (pending[i].time < VALID_TIME) {
                pending[i].time = 0;    // Unknown
            }
        }
        if (storage_mount() == ESP_OK) {
            if (storage_append(pending, pending_count) == ESP_OK) {
                ESP_LOGW(TAG, "Readings saved in the flash");
            }
            storage_unmount();
        }
        pending_count = 0;
    }
}

static void run_cycle(bool send_now)
{
    cycle++;
    sample_t sample = sensors_read();
    sample.time = time(NULL);
    pending[pending_count++] = sample;
    ESP_LOGI(TAG, "Cycle %" PRIu32 ": light %" PRId32 " mV, temperature %.1f C, %d of %d readings",
             cycle, sample.light_mv, sample.temperature / 10.0, pending_count, CONFIG_LOGGER_BATCH_SIZE);

    if (send_now || pending_count == CONFIG_LOGGER_BATCH_SIZE) {
        transmit();
    }
}

#if CONFIG_LOGGER_STAY_AWAKE
/* Test mode: same cycle, without deep sleep. Returns true if the button was pressed */
static bool wait_next_cycle(void)
{
    for (int i = 0; i < CONFIG_LOGGER_INTERVAL_S * 10; i++) {
        if (gpio_get_level(BUTTON_GPIO) == 0) {
            return true;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    return false;
}
#else
static void sleep_until_next_cycle(void)
{
    /* Discount the time spent awake, so the interval stays constant */
    int64_t sleep_us = CONFIG_LOGGER_INTERVAL_S * 1000000LL - esp_timer_get_time();
    if (sleep_us < 1000000) {
        sleep_us = 1000000;
    }

    /* With the button still pressed, the board would wake up immediately */
    while (gpio_get_level(BUTTON_GPIO) == 0) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(sleep_us));
    ESP_ERROR_CHECK(esp_sleep_enable_ext0_wakeup(BUTTON_GPIO, 0));
    ESP_ERROR_CHECK(rtc_gpio_pullup_en(BUTTON_GPIO));
    ESP_ERROR_CHECK(rtc_gpio_pulldown_dis(BUTTON_GPIO));
    ESP_ERROR_CHECK(esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON)); // Keeps the pull-up

    ESP_LOGI(TAG, "Sleeping for %" PRId64 " s", sleep_us / 1000000);
    esp_deep_sleep_start();
}
#endif

static void init_button(void)
{
    rtc_gpio_deinit(BUTTON_GPIO);   // Back to a normal GPIO after the deep sleep
    gpio_config_t config = {
        .pin_bit_mask = 1ULL << BUTTON_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&config));
}

void app_main(void)
{
    /* Used by the Wi-Fi */
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    init_button();

#if CONFIG_LOGGER_STAY_AWAKE
    bool send_now = false;
    while (1) {
        run_cycle(send_now);
        send_now = wait_next_cycle();
    }
#else
    /* The button may already be released when the program starts: check what woke the board */
    run_cycle(esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0);
    sleep_until_next_cycle();
#endif
}
