/******************************************************************************
* LAB - Light Sleep with Touch Wakeup
* Wakes up from light sleep when the touch pad is pressed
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
#include <inttypes.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_idf_version.h"
#include "esp_bit_defs.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "driver/uart.h"
#include "sdkconfig.h"
#include "touch_wakeup.h"

static const char *TAG = "TOUCH WAKEUP";

static bool woke_by_touch(void)
{
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)
    return esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_TOUCHPAD);     //more than one source is possible
#else
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TOUCHPAD;
#endif
}

void app_main(void)
{
    ESP_LOGI(TAG, "Do not touch the pad during the calibration");
    vTaskDelay(pdMS_TO_TICKS(1000));
    touch_wakeup_init();

    while (true)
    {
        ESP_LOGI(TAG, "Entering light sleep. Touch GPIO%d to wake up", TOUCH_GPIO);
        uart_wait_tx_idle_polling(CONFIG_ESP_CONSOLE_UART_NUM);     //sends the log before sleeping

        int64_t before = esp_timer_get_time();
        esp_err_t err = esp_light_sleep_start();
        int64_t after = esp_timer_get_time();

        if (err != ESP_OK)
        {
            ESP_LOGW(TAG, "Sleep rejected: %s", esp_err_to_name(err));
        }
        else if (woke_by_touch())
        {
            ESP_LOGI(TAG, "Wakeup by touch, slept for %" PRId64 " ms", (after - before) / 1000);
        }
        else
        {
            ESP_LOGI(TAG, "Wakeup by another source");
        }

        touch_wait_release();                       //otherwise it would wake up again at once
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
