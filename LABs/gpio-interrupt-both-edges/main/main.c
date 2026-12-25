/******************************************************************************
* LAB - Interrupt on Both Edges
* The LED stays on while the button is pressed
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
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_log.h"

//pin mapping
#define LED1_PIN 12
#define LED2_PIN 13
#define BUTTON1_PIN 2
#define BUTTON2_PIN 3

#define DEBOUNCE_MS 20

static const char *TAG = "BOTH EDGES";

static QueueHandle_t gpio_evt_queue = NULL;

//the same handler for both edges and both buttons
static void IRAM_ATTR gpio_isr_handler(void *arg)
{
    uint32_t gpio_num = (uint32_t)arg;
    BaseType_t higher_priority_task_woken = pdFALSE;
    xQueueSendFromISR(gpio_evt_queue, &gpio_num, &higher_priority_task_woken);
    if (higher_priority_task_woken == pdTRUE)
    {
        portYIELD_FROM_ISR();
    }
}

static void button_task(void *arg)
{
    uint32_t gpio_num;

    while (true)
    {
        xQueueReceive(gpio_evt_queue, &gpio_num, portMAX_DELAY);

        //wait for the bounce to end and read the final level, which tells the edge:
        //0 = pressed (falling edge), 1 = released (rising edge)
        vTaskDelay(pdMS_TO_TICKS(DEBOUNCE_MS));
        int pressed = (gpio_get_level(gpio_num) == 0);

        gpio_set_level(gpio_num == BUTTON1_PIN ? LED1_PIN : LED2_PIN, pressed);
        ESP_LOGI(TAG, "Button %d %s", (int)gpio_num, pressed ? "pressed" : "released");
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
        .pin_bit_mask = (1ULL << BUTTON1_PIN) | (1ULL << BUTTON2_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .intr_type = GPIO_INTR_ANYEDGE,         //falling and rising edges
    };
    gpio_config(&button_conf);

    //the queue must exist before the interrupts are enabled
    gpio_evt_queue = xQueueCreate(20, sizeof(uint32_t));
    xTaskCreate(button_task, "button_task", 3072, NULL, 2, NULL);

    gpio_install_isr_service(ESP_INTR_FLAG_LEVEL1);
    gpio_isr_handler_add(BUTTON1_PIN, gpio_isr_handler, (void *)BUTTON1_PIN);
    gpio_isr_handler_add(BUTTON2_PIN, gpio_isr_handler, (void *)BUTTON2_PIN);
}
