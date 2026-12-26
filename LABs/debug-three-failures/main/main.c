/******************************************************************************
* LAB - Find the Three Failures
* Corrected version of the project with three failures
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
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define LED_PIN             12
#define BUTTON_SENSOR       2
#define BUTTON_REPORT       3
#define BUTTON_MEASURE      4

static const char *TAG = "LAB";

typedef struct {
    const char *name;
    int value;
} sensor_t;

static const sensor_t sensors[] = {
    { .name = "temperature", .value = 25 },
    { .name = "humidity",    .value = 60 },
};

static SemaphoreHandle_t measurement_ready;

static void blink_task(void *arg)
{
    bool led_on = false;

    while (true)
    {
        led_on = !led_on;
        gpio_set_level(LED_PIN, led_on);
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}

//returns the sensor with this name, or NULL if it does not exist
static const sensor_t *find_sensor(const char *name)
{
    for (int i = 0; i < sizeof(sensors) / sizeof(sensors[0]); i++)
    {
        if (strcmp(sensors[i].name, name) == 0)
        {
            return &sensors[i];
        }
    }
    return NULL;
}

//button on GPIO2
static void sensor_task(void *arg)
{
    const sensor_t *sensor = find_sensor("pressure");

    //failure 1: the sensor "pressure" does not exist, so find_sensor returns NULL
    if (sensor == NULL)
    {
        ESP_LOGW(TAG, "Sensor not found");
    }
    else
    {
        ESP_LOGI(TAG, "%s: %d", sensor->name, sensor->value);
    }
    vTaskDelete(NULL);
}

//button on GPIO3
static void report_task(void *arg)
{
    char report[2048];

    memset(report, 0, sizeof(report));
    int length = 0;
    for (int i = 0; i < sizeof(sensors) / sizeof(sensors[0]); i++)
    {
        length += snprintf(report + length, sizeof(report) - length, "%s=%d;", sensors[i].name, sensors[i].value);
    }
    ESP_LOGI(TAG, "Report: %s", report);
    vTaskDelete(NULL);
}

//does the measurement and tells measure_task that it is ready
static void adc_task(void *arg)
{
    ESP_LOGI(TAG, "Measuring");
    vTaskDelay(pdMS_TO_TICKS(1000));
    xSemaphoreGive(measurement_ready);
    vTaskDelete(NULL);
}

//button on GPIO4
static void measure_task(void *arg)
{
    //failure 3: the empty loop used all the CPU time. The semaphore blocks the task and frees the CPU
    if (xSemaphoreTake(measurement_ready, pdMS_TO_TICKS(3000)) != pdTRUE)
    {
        ESP_LOGE(TAG, "The measurement did not finish");
        vTaskDelete(NULL);
    }

    ESP_LOGI(TAG, "Measurement finished");
    vTaskDelete(NULL);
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
    int sensor_level = 1;
    int report_level = 1;
    int measure_level = 1;

    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    button_init(BUTTON_SENSOR);
    button_init(BUTTON_REPORT);
    button_init(BUTTON_MEASURE);

    measurement_ready = xSemaphoreCreateBinary();

    xTaskCreate(blink_task, "blink", 2048, NULL, 2, NULL);
    ESP_LOGI(TAG, "Ready. Press the buttons on GPIO2, GPIO3 and GPIO4");

    while (true)
    {
        if (button_pressed(BUTTON_SENSOR, &sensor_level))
        {
            xTaskCreate(sensor_task, "sensor", 3072, NULL, 3, NULL);
        }
        if (button_pressed(BUTTON_REPORT, &report_level))
        {
            //failure 2: the buffer has 2048 bytes and the stack also had 2048
            xTaskCreate(report_task, "report", 5120, NULL, 3, NULL);
        }
        if (button_pressed(BUTTON_MEASURE, &measure_level))
        {
            xTaskCreate(adc_task, "adc", 3072, NULL, 1, NULL);
            xTaskCreate(measure_task, "measure", 3072, NULL, 5, NULL);
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
