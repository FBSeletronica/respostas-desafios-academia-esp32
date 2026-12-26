/******************************************************************************
* LAB - Logging
* Simulates a system with states and uses all the log levels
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
#include "esp_log.h"

//one tag for each part of the system, so each one can have its own level
static const char *TAG_SYSTEM = "SYSTEM";
static const char *TAG_SENSOR = "SENSOR";

#define TEMPERATURE_LIMIT 30

typedef enum {
    STATE_INIT,
    STATE_PROCESSING,
    STATE_ERROR,
} system_state_t;

//simulated sensor: goes from 24 to 32 degrees
static int sensor_read(void)
{
    static int temperature = 22;

    temperature += 2;
    if (temperature > 32)
    {
        temperature = 24;
    }
    ESP_LOGV(TAG_SENSOR, "sensor_read() called");
    ESP_LOGD(TAG_SENSOR, "Raw value: %d", temperature);
    return temperature;
}

//runs the current state and returns the next one
static system_state_t system_run(system_state_t state)
{
    ESP_LOGV(TAG_SYSTEM, "system_run() called, state %d", state);

    switch (state)
    {
        case STATE_INIT:
            ESP_LOGI(TAG_SYSTEM, "Initializing");
            return STATE_PROCESSING;

        case STATE_PROCESSING:
        {
            int temperature = sensor_read();
            ESP_LOGI(TAG_SYSTEM, "Processing: %d degrees", temperature);

            if (temperature > TEMPERATURE_LIMIT)
            {
                return STATE_ERROR;
            }
            if (temperature == TEMPERATURE_LIMIT)
            {
                ESP_LOGW(TAG_SYSTEM, "Temperature at the limit");
            }
            return STATE_PROCESSING;
        }

        case STATE_ERROR:
        default:
            ESP_LOGE(TAG_SYSTEM, "Temperature above the limit. Restarting the system");
            return STATE_INIT;
    }
}

void app_main(void)
{
    //levels used in each round: {SYSTEM, SENSOR}
    static const esp_log_level_t levels[][2] = {
        { ESP_LOG_INFO, ESP_LOG_INFO },         //normal use
        { ESP_LOG_WARN, ESP_LOG_NONE },         //only the problems
        { ESP_LOG_INFO, ESP_LOG_VERBOSE },      //investigating only the sensor
    };
    const int rounds = sizeof(levels) / sizeof(levels[0]);

    system_state_t state = STATE_INIT;
    int round = 0;

    while (true)
    {
        esp_log_level_set(TAG_SYSTEM, levels[round][0]);
        esp_log_level_set(TAG_SENSOR, levels[round][1]);
        printf("\n--- SYSTEM level: %d, SENSOR level: %d ---\n", levels[round][0], levels[round][1]);

        for (int i = 0; i < 7; i++)             //7 steps = one complete cycle of the states
        {
            state = system_run(state);
            vTaskDelay(pdMS_TO_TICKS(500));
        }
        round = (round + 1) % rounds;
    }
}
