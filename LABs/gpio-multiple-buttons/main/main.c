/******************************************************************************
* LAB - Multiple Buttons
* Each button toggles its own LED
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
#include "esp_log.h"

//pins map
#define LED1_PIN 12
#define LED2_PIN 13
#define BUTTON1_PIN 2
#define BUTTON2_PIN 3

static const char *TAG = "MULTIPLE BUTTONS";

//everything a button needs. To add another button, add one line to the table
typedef struct {
    gpio_num_t button;      //button pin
    gpio_num_t led;         //pin of the LED controlled by this button
    int last_level;         //last level read (1 = released, because of the pull-up)
    bool led_on;            //LED state
} channel_t;

static channel_t channels[] = {
    { .button = BUTTON1_PIN, .led = LED1_PIN, .last_level = 1 },
    { .button = BUTTON2_PIN, .led = LED2_PIN, .last_level = 1 },
};

#define CHANNEL_COUNT (sizeof(channels) / sizeof(channels[0]))

void app_main(void)
{
    for (int i = 0; i < CHANNEL_COUNT; i++)
    {
        gpio_reset_pin(channels[i].led);
        gpio_set_direction(channels[i].led, GPIO_MODE_OUTPUT);

        gpio_reset_pin(channels[i].button);
        gpio_set_direction(channels[i].button, GPIO_MODE_INPUT);
        gpio_set_pull_mode(channels[i].button, GPIO_PULLUP_ONLY);
    }

    while (true)
    {
        for (int i = 0; i < CHANNEL_COUNT; i++)
        {
            int level = gpio_get_level(channels[i].button);

            if (level != channels[i].last_level)            //the button changed
            {
                channels[i].last_level = level;
                if (level == 0)                             //pressed: toggle the LED
                {
                    channels[i].led_on = !channels[i].led_on;
                    gpio_set_level(channels[i].led, channels[i].led_on);
                    ESP_LOGI(TAG, "Button %d pressed: LED %d %s", channels[i].button, channels[i].led,
                             channels[i].led_on ? "ON" : "OFF");
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(50));                      //also filters the bounce of the buttons
    }
}
