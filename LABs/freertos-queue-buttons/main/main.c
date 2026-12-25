/******************************************************************************
* LAB - Buttons with Queue
* Each button changes the color of the RGB LED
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

//RGB LED of the Franzininho WiFi LAB01
#define LED_RED_PIN   14
#define LED_GREEN_PIN 13
#define LED_BLUE_PIN  12

#define DEBOUNCE_MS 200

static const char *TAG = "QUEUE BUTTONS";

typedef enum {
    ACTION_RED,         //toggle the red
    ACTION_GREEN,       //toggle the green
    ACTION_BLUE,        //toggle the blue
    ACTION_OFF,         //turn everything off
} action_t;

//action of each button. To add another button, add one line
typedef struct {
    gpio_num_t gpio;
    action_t action;
} button_t;

static const button_t buttons[] = {
    { .gpio = GPIO_NUM_2, .action = ACTION_RED },
    { .gpio = GPIO_NUM_3, .action = ACTION_GREEN },
    { .gpio = GPIO_NUM_4, .action = ACTION_BLUE },
    { .gpio = GPIO_NUM_5, .action = ACTION_OFF },
};

#define BUTTON_COUNT (sizeof(buttons) / sizeof(buttons[0]))

static QueueHandle_t button_queue;      //from the interrupt to the button task: button index
static QueueHandle_t action_queue;      //from the button task to the LED task: action

static void IRAM_ATTR gpio_isr_handler(void *arg)
{
    uint32_t index = (uint32_t)arg;
    BaseType_t higher_priority_task_woken = pdFALSE;
    xQueueSendFromISR(button_queue, &index, &higher_priority_task_woken);
    if (higher_priority_task_woken == pdTRUE)
    {
        portYIELD_FROM_ISR();
    }
}

//removes the bounce and converts the button into an action
static void button_task(void *arg)
{
    TickType_t last_press[BUTTON_COUNT] = {0};      //one time for each button
    uint32_t index;

    while (1)
    {
        xQueueReceive(button_queue, &index, portMAX_DELAY);

        TickType_t now = xTaskGetTickCount();
        if (now - last_press[index] >= pdMS_TO_TICKS(DEBOUNCE_MS))
        {
            last_press[index] = now;
            ESP_LOGI(TAG, "Button on GPIO%d", buttons[index].gpio);
            xQueueSend(action_queue, &buttons[index].action, portMAX_DELAY);
        }
    }
}

//the only task that controls the LED
static void led_task(void *arg)
{
    int red = 0, green = 0, blue = 0;
    action_t action;

    while (1)
    {
        xQueueReceive(action_queue, &action, portMAX_DELAY);

        switch (action)
        {
        case ACTION_RED:
            red ^= 1;
            break;
        case ACTION_GREEN:
            green ^= 1;
            break;
        case ACTION_BLUE:
            blue ^= 1;
            break;
        case ACTION_OFF:
            red = green = blue = 0;
            break;
        }

        gpio_set_level(LED_RED_PIN, red);
        gpio_set_level(LED_GREEN_PIN, green);
        gpio_set_level(LED_BLUE_PIN, blue);
        ESP_LOGI(TAG, "Red %d, green %d, blue %d", red, green, blue);
    }
}

void app_main(void)
{
    gpio_config_t led_conf = {
        .pin_bit_mask = (1ULL << LED_RED_PIN) | (1ULL << LED_GREEN_PIN) | (1ULL << LED_BLUE_PIN),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&led_conf);

    //the queues must exist before the tasks and the interrupts
    button_queue = xQueueCreate(10, sizeof(uint32_t));
    action_queue = xQueueCreate(10, sizeof(action_t));

    xTaskCreate(button_task, "button_task", 3072, NULL, 2, NULL);
    xTaskCreate(led_task, "led_task", 3072, NULL, 1, NULL);

    gpio_install_isr_service(ESP_INTR_FLAG_LEVEL1);
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        gpio_config_t button_conf = {
            .pin_bit_mask = 1ULL << buttons[i].gpio,
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_ENABLE,
            .intr_type = GPIO_INTR_NEGEDGE,
        };
        gpio_config(&button_conf);
        gpio_isr_handler_add(buttons[i].gpio, gpio_isr_handler, (void *)i);
    }
}
