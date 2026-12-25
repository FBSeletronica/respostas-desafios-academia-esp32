/******************************************************************************
* LAB - Task Control
* A task that monitors and restarts another one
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
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define LED_PIN     12
#define BUTTON_PIN  3

#define COUNTER_MAX 100

//Deleting a task that is in the middle of a log message could lock the log for the others.
//The deleted task always has a higher priority and runs in the same core as the one that
//deletes it. So, when it is deleted, it is waiting in vTaskDelay().
//app_main, which deletes the monitor, has priority 1
#define MONITOR_PRIORITY 2      //deletes the counter
#define COUNTER_PRIORITY 3

static const char *TAG_COUNTER = "COUNTER";
static const char *TAG_MONITOR = "MONITOR";
static const char *TAG_MAIN = "MAIN";

static TaskHandle_t counter_handle = NULL;
static TaskHandle_t monitor_handle = NULL;

static volatile int counter = 0;        //written by one task and read by the other

static void vTaskCounter(void *pvParameters)
{
    counter = 0;
    while (1)
    {
        counter++;
        ESP_LOGI(TAG_COUNTER, "Counter: %d", counter);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void create_counter(void)
{
    xTaskCreatePinnedToCore(vTaskCounter, "vTaskCounter", 3072, NULL, COUNTER_PRIORITY, &counter_handle, 0);
}

static void vTaskMonitor(void *pvParameters)
{
    while (1)
    {
        if (counter > COUNTER_MAX)
        {
            ESP_LOGW(TAG_MONITOR, "Counter above %d: restarting the task", COUNTER_MAX);
            vTaskDelete(counter_handle);
            create_counter();

            //signal the action with the LED
            gpio_set_level(LED_PIN, 1);
            vTaskDelay(pdMS_TO_TICKS(300));
            gpio_set_level(LED_PIN, 0);
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void app_main(void)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    gpio_reset_pin(BUTTON_PIN);
    gpio_set_direction(BUTTON_PIN, GPIO_MODE_INPUT);
    gpio_set_pull_mode(BUTTON_PIN, GPIO_PULLUP_ONLY);

    create_counter();
    xTaskCreatePinnedToCore(vTaskMonitor, "vTaskMonitor", 3072, NULL, MONITOR_PRIORITY, &monitor_handle, 0);

    while (1)
    {
        if (gpio_get_level(BUTTON_PIN) == 0 && monitor_handle != NULL)
        {
            vTaskDelete(monitor_handle);
            monitor_handle = NULL;              //never delete the same task twice
            gpio_set_level(LED_PIN, 0);         //the task may have been deleted with the LED on
            ESP_LOGW(TAG_MAIN, "Monitor deleted: the counter is no longer restarted");
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
