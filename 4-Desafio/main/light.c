/******************************************************************************
* Challenge 4 - Smart Doorbell
* Visual effect with the RGB LED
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
#include <stdbool.h>
#include <stdint.h>
#include "driver/ledc.h"
#include "esp_err.h"

#include "light.h"

#define FADE_TIME_MS    300
#define ROUNDS          2
#define COLORS          3       // Red, green and blue

/* RGB LED of the Franzininho WiFi LAB01 */
static const int pins[COLORS] = { 14, 13, 12 };

static void init_once(void)
{
    static bool ready = false;
    if (ready) {
        return;
    }

    ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    for (int i = 0; i < COLORS; i++) {
        ledc_channel_config_t channel = {
            .gpio_num = pins[i],
            .speed_mode = LEDC_LOW_SPEED_MODE,
            .channel = LEDC_CHANNEL_0 + i,
            .timer_sel = LEDC_TIMER_0,
        };
        ESP_ERROR_CHECK(ledc_channel_config(&channel));
    }
    ESP_ERROR_CHECK(ledc_fade_func_install(0));
    ready = true;
}

static void fade_to(const uint8_t *color)
{
    for (int i = 0; i < COLORS; i++) {
        ledc_set_fade_with_time(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0 + i, color[i], FADE_TIME_MS);
    }
    /* The three fades run together: only the last one waits */
    for (int i = 0; i < COLORS; i++) {
        ledc_fade_start(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0 + i,
                        i == COLORS - 1 ? LEDC_FADE_WAIT_DONE : LEDC_FADE_NO_WAIT);
    }
}

void light_effect(void)
{
    static const uint8_t colors[][COLORS] = {
        { 255, 0, 0 }, { 255, 120, 0 }, { 0, 255, 0 },
        { 0, 200, 200 }, { 0, 0, 255 }, { 200, 0, 200 },
    };

    init_once();
    for (int round = 0; round < ROUNDS; round++) {
        for (int i = 0; i < sizeof(colors) / sizeof(colors[0]); i++) {
            fade_to(colors[i]);
        }
    }
    fade_to((const uint8_t[COLORS]) { 0, 0, 0 });
}
