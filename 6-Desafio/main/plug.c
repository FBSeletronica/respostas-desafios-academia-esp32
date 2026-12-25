/******************************************************************************
* Challenge 6 - Smart Plug
* Relays, local buttons and time limit of the plugs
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
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "iot_button.h"
#include "button_gpio.h"
#include "app_reset.h"

#include "plug.h"

#define WIFI_RESET_SECONDS       3
#define FACTORY_RESET_SECONDS    10

static const char *TAG = "plug";

typedef struct {
    gpio_num_t relay_gpio;
    gpio_num_t button_gpio;
    bool on;
    int limit_min;
    esp_timer_handle_t timer;
} plug_t;

static plug_t plugs[PLUG_COUNT] = {
    { .relay_gpio = CONFIG_PLUG1_RELAY_GPIO, .button_gpio = CONFIG_PLUG1_BUTTON_GPIO },
    { .relay_gpio = CONFIG_PLUG2_RELAY_GPIO, .button_gpio = CONFIG_PLUG2_BUTTON_GPIO },
};

typedef struct {
    int index;
    plug_event_t type;
} plug_message_t;

static QueueHandle_t event_queue;
static SemaphoreHandle_t mutex;     // The app, the buttons and the timers change the plugs
static plug_event_cb_t event_callback;

/* Restart or stop the timer according to the state and the limit. Call with the mutex taken */
static void update_timer(plug_t *plug)
{
    esp_timer_stop(plug->timer);    // Returns an error if it is not running: that is fine
    if (plug->on && plug->limit_min > 0) {
        ESP_ERROR_CHECK(esp_timer_start_once(plug->timer, plug->limit_min * 60 * 1000000ULL));
    }
}

/* Call with the mutex taken */
static void apply(int index, bool on)
{
    plug_t *plug = &plugs[index];
    plug->on = on;
    gpio_set_level(plug->relay_gpio, on ? CONFIG_RELAY_ACTIVE_LEVEL : !CONFIG_RELAY_ACTIVE_LEVEL);
    update_timer(plug);
    ESP_LOGI(TAG, "Plug %d %s", index + 1, on ? "ON" : "OFF");
}

void plug_set(int index, bool on)
{
    xSemaphoreTake(mutex, portMAX_DELAY);
    apply(index, on);
    xSemaphoreGive(mutex);
}

void plug_set_limit(int index, int minutes)
{
    xSemaphoreTake(mutex, portMAX_DELAY);
    plugs[index].limit_min = minutes;
    update_timer(&plugs[index]);
    xSemaphoreGive(mutex);
    ESP_LOGI(TAG, "Plug %d: time limit of %d min", index + 1, minutes);
}

/* The button and timer callbacks only send the event. The task does the work */
static void button_cb(void *button_handle, void *usr_data)
{
    plug_message_t message = { .index = (int)usr_data, .type = PLUG_EVENT_BUTTON };
    xQueueSend(event_queue, &message, 0);
}

static void timer_cb(void *arg)
{
    plug_message_t message = { .index = (int)arg, .type = PLUG_EVENT_TIMEOUT };
    xQueueSend(event_queue, &message, 0);
}

static void plug_task(void *arg)
{
    plug_message_t message;
    while (1) {
        xQueueReceive(event_queue, &message, portMAX_DELAY);

        xSemaphoreTake(mutex, portMAX_DELAY);
        bool changed = true;
        if (message.type == PLUG_EVENT_BUTTON) {
            apply(message.index, !plugs[message.index].on);
        } else if (plugs[message.index].on && !esp_timer_is_active(plugs[message.index].timer)) {
            apply(message.index, false);
        } else {
            changed = false;    // Turned off or restarted just before the timeout
        }
        bool on = plugs[message.index].on;
        xSemaphoreGive(mutex);

        if (changed && event_callback) {
            event_callback(message.index, message.type, on);
        }
    }
}

void plug_init(plug_event_cb_t callback)
{
    event_callback = callback;
    mutex = xSemaphoreCreateMutex();
    event_queue = xQueueCreate(8, sizeof(plug_message_t));

    for (int i = 0; i < PLUG_COUNT; i++) {
        gpio_config_t relay_config = {
            .pin_bit_mask = 1ULL << plugs[i].relay_gpio,
            .mode = GPIO_MODE_OUTPUT,
        };
        gpio_set_level(plugs[i].relay_gpio, !CONFIG_RELAY_ACTIVE_LEVEL);
        ESP_ERROR_CHECK(gpio_config(&relay_config));

        esp_timer_create_args_t timer_config = {
            .callback = timer_cb,
            .arg = (void *)i,
            .name = "plug_limit",
        };
        ESP_ERROR_CHECK(esp_timer_create(&timer_config, &plugs[i].timer));

        button_config_t button_config = {0};
        button_gpio_config_t gpio_button_config = {
            .gpio_num = plugs[i].button_gpio,
            .active_level = 0,
        };
        button_handle_t button = NULL;
        ESP_ERROR_CHECK(iot_button_new_gpio_device(&button_config, &gpio_button_config, &button));
        ESP_ERROR_CHECK(iot_button_register_cb(button, BUTTON_PRESS_DOWN, NULL, button_cb, (void *)i));
    }

    /* BOOT button: Wi-Fi and factory reset */
    app_reset_button_register(app_reset_button_create(CONFIG_RESET_BUTTON_GPIO, 0),
                              WIFI_RESET_SECONDS, FACTORY_RESET_SECONDS);

    xTaskCreate(plug_task, "plug_task", 4096, NULL, 5, NULL);
}
