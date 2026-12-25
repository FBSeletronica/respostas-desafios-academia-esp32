/******************************************************************************
* LAB - LDR with ADC
* Turns on an LED according to the light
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
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

#define LED_PIN         12
#define LDR_CHANNEL     ADC_CHANNEL_0   //GPIO1 on the ESP32-S2

//change the limit according to the values you see in the log
#define LIMIT           4000
#define HYSTERESIS      300             //avoids blinking when the value is close to the limit

static const char *TAG = "LDR";

void app_main(void)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    //ADC1
    adc_oneshot_unit_handle_t adc1_handle;
    adc_oneshot_unit_init_cfg_t unit_config = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_config, &adc1_handle));

    adc_oneshot_chan_cfg_t channel_config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,       //widest input range
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, LDR_CHANNEL, &channel_config));

    bool led_on = false;

    while (1)
    {
        int value;
        ESP_ERROR_CHECK(adc_oneshot_read(adc1_handle, LDR_CHANNEL, &value));

        if (value > LIMIT)                          //above the limit: turn on
        {
            led_on = true;
        }
        else if (value < LIMIT - HYSTERESIS)        //turn off only well below the limit
        {
            led_on = false;
        }
        gpio_set_level(LED_PIN, led_on);

        ESP_LOGI(TAG, "LDR: %d, LED %s", value, led_on ? "ON" : "OFF");
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
