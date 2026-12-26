/******************************************************************************
* LAB - Adjustable Blink with GPTimer
* Blinks an LED with the GPTimer and changes the time with two buttons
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
#include "driver/gptimer.h"
#include "esp_attr.h"
#include "esp_log.h"

#define LED_PIN         12
#define BUTTON_FASTER   2
#define BUTTON_SLOWER   3

#define TIME_START_MS   500
#define TIME_MIN_MS     100
#define TIME_MAX_MS     1000
#define TIME_STEP_MS    100

static const char *TAG = "ADJUSTABLE BLINK";

//runs in an interrupt: only changes the LED
static bool IRAM_ATTR on_alarm(gptimer_handle_t timer, const gptimer_alarm_event_data_t *event, void *arg)
{
    static bool led_on = false;

    led_on = !led_on;
    gpio_set_level(LED_PIN, led_on);
    return false;                                   //no task was unblocked
}

static void set_time(gptimer_handle_t timer, int time_ms)
{
    gptimer_alarm_config_t alarm = {
        .alarm_count = time_ms * 1000,              //1 count = 1 us
        .reload_count = 0,
        .flags.auto_reload_on_alarm = true,
    };
    //starts from zero. Otherwise, the count could already be above the new alarm
    ESP_ERROR_CHECK(gptimer_set_raw_count(timer, 0));
    ESP_ERROR_CHECK(gptimer_set_alarm_action(timer, &alarm));
    ESP_LOGI(TAG, "The LED changes every %d ms", time_ms);
}

static void button_init(int pin)
{
    gpio_reset_pin(pin);
    gpio_set_direction(pin, GPIO_MODE_INPUT);
    gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
}

//returns true once for each press
static bool button_pressed(int pin, int *last_level)
{
    int level = gpio_get_level(pin);
    bool pressed = (*last_level == 1 && level == 0);

    *last_level = level;
    return pressed;
}

void app_main(void)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    button_init(BUTTON_FASTER);
    button_init(BUTTON_SLOWER);

    gptimer_handle_t timer;
    gptimer_config_t config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = 1000000,                   //1 MHz
    };
    ESP_ERROR_CHECK(gptimer_new_timer(&config, &timer));

    gptimer_event_callbacks_t callbacks = {
        .on_alarm = on_alarm,
    };
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(timer, &callbacks, NULL));
    ESP_ERROR_CHECK(gptimer_enable(timer));

    int time_ms = TIME_START_MS;
    set_time(timer, time_ms);
    ESP_ERROR_CHECK(gptimer_start(timer));

    int faster_level = 1;
    int slower_level = 1;
    while (true)
    {
        int new_time = time_ms;

        if (button_pressed(BUTTON_FASTER, &faster_level))
        {
            new_time -= TIME_STEP_MS;
        }
        if (button_pressed(BUTTON_SLOWER, &slower_level))
        {
            new_time += TIME_STEP_MS;
        }

        if (new_time != time_ms && new_time >= TIME_MIN_MS && new_time <= TIME_MAX_MS)
        {
            time_ms = new_time;
            set_time(timer, time_ms);
        }
        vTaskDelay(pdMS_TO_TICKS(50));              //also filters the bounce of the buttons
    }
}
