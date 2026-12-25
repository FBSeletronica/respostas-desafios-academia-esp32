/******************************************************************************
* LAB - Event Group with Button
* A button unblocks a task with an event group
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
#include "freertos/event_groups.h"
#include "driver/gpio.h"
#include "esp_log.h"

//pin mapping
#define LED1_PIN 21
#define LED2_PIN 14
#define BUTTON_PIN 2

#define DEBOUNCE_MS 30

//event bits
#define BUTTON_BIT (1 << 0)     //set by the button
#define TIME_BIT   (1 << 1)     //set every 5 seconds

static const char *TAG = "EVENT GROUP";

static EventGroupHandle_t events;

//reads the button with debounce and generates the event
static void button_task(void *arg)
{
    int last_level = 1;     //released

    while (1)
    {
        int level = gpio_get_level(BUTTON_PIN);
        if (level != last_level)
        {
            vTaskDelay(pdMS_TO_TICKS(DEBOUNCE_MS));         //wait and confirm the change
            if (gpio_get_level(BUTTON_PIN) == level)
            {
                last_level = level;
                if (level == 0)
                {
                    ESP_LOGI(TAG, "Button pressed");
                    xEventGroupSetBits(events, BUTTON_BIT);
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

//unblocked by the button
static void led1_task(void *arg)
{
    int led = 0;
    while (1)
    {
        //pdTRUE: clears the bit, so the task blocks again until the next press
        xEventGroupWaitBits(events, BUTTON_BIT, pdTRUE, pdTRUE, portMAX_DELAY);
        led ^= 1;
        gpio_set_level(LED1_PIN, led);
        ESP_LOGI(TAG, "LED 1 task unblocked by the button");
    }
}

//unblocked by the time
static void led2_task(void *arg)
{
    int led = 0;
    while (1)
    {
        xEventGroupWaitBits(events, TIME_BIT, pdTRUE, pdTRUE, portMAX_DELAY);
        led ^= 1;
        gpio_set_level(LED2_PIN, led);
        ESP_LOGI(TAG, "LED 2 task unblocked by the time");
    }
}

void app_main(void)
{
    gpio_config_t led_conf = {
        .pin_bit_mask = (1ULL << LED1_PIN) | (1ULL << LED2_PIN),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&led_conf);

    gpio_config_t button_conf = {
        .pin_bit_mask = 1ULL << BUTTON_PIN,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&button_conf);

    events = xEventGroupCreate();       //before the tasks that use it

    xTaskCreate(button_task, "button_task", 3072, NULL, 2, NULL);
    xTaskCreate(led1_task, "led1_task", 3072, NULL, 1, NULL);
    xTaskCreate(led2_task, "led2_task", 3072, NULL, 1, NULL);

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(5000));
        xEventGroupSetBits(events, TIME_BIT);
    }
}
