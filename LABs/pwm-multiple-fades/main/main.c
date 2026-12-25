/******************************************************************************
* LAB - Independent Fades
* Two LEDs with different fade times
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
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/ledc.h"

#define LED1_PIN 12
#define LED2_PIN 13

#define DUTY_RESOLUTION LEDC_TIMER_12_BIT
#define DUTY_MAX        ((1 << 12) - 1)     //4095, with 12 bits

//settings of each LED
typedef struct {
    int gpio;
    ledc_channel_t channel;
    int fade_in_ms;
    int fade_out_ms;
} fade_led_t;

static const fade_led_t leds[] = {
    { .gpio = LED1_PIN, .channel = LEDC_CHANNEL_0, .fade_in_ms = 2000, .fade_out_ms = 1000 },
    { .gpio = LED2_PIN, .channel = LEDC_CHANNEL_1, .fade_in_ms = 1000, .fade_out_ms = 3000 },
};

#define LED_COUNT (sizeof(leds) / sizeof(leds[0]))

//one task for each LED. LEDC_FADE_WAIT_DONE blocks only the task of that LED
static void fade_task(void *arg)
{
    const fade_led_t *led = arg;

    while (1)
    {
        ledc_set_fade_time_and_start(LEDC_LOW_SPEED_MODE, led->channel, DUTY_MAX, led->fade_in_ms, LEDC_FADE_WAIT_DONE);
        ledc_set_fade_time_and_start(LEDC_LOW_SPEED_MODE, led->channel, 0, led->fade_out_ms, LEDC_FADE_WAIT_DONE);
    }
}

void app_main(void)
{
    //the two channels share the same timer: same frequency and resolution
    ledc_timer_config_t timer_conf = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .duty_resolution = DUTY_RESOLUTION,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer_conf));

    for (int i = 0; i < LED_COUNT; i++)
    {
        ledc_channel_config_t channel_conf = {
            .speed_mode = LEDC_LOW_SPEED_MODE,
            .channel = leds[i].channel,
            .timer_sel = LEDC_TIMER_0,
            .gpio_num = leds[i].gpio,
            .duty = 0,
        };
        ESP_ERROR_CHECK(ledc_channel_config(&channel_conf));
    }

    ESP_ERROR_CHECK(ledc_fade_func_install(0));

    for (int i = 0; i < LED_COUNT; i++)
    {
        xTaskCreate(fade_task, "fade_task", 2048, (void *)&leds[i], 1, NULL);
    }
}
