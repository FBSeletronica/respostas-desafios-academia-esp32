/******************************************************************************
* LAB - Waveforms with the DAC
* Generates a sine, triangle or sawtooth wave with the DAC and DMA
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
#include <math.h>
#include <stdlib.h>
#include "driver/dac_continuous.h"
#include "esp_log.h"
#include "esp_err.h"
#include "sdkconfig.h"

#define WAVE_FREQ_HZ    CONFIG_WAVE_FREQ_HZ
#define WAVE_PEAK       CONFIG_WAVE_PEAK

//the DAC converts about 100 thousand points per second.
//The number of points of each period depends on the frequency of the wave and is a multiple of 4
#define TARGET_SAMPLE_RATE  100000
#define POINTS_PER_PERIOD   ((TARGET_SAMPLE_RATE / WAVE_FREQ_HZ) & ~3)

#if CONFIG_IDF_TARGET_ESP32
#define DAC_GPIO 26     //DAC channel 1
#else
#define DAC_GPIO 18     //DAC channel 1
#endif

static const char *TAG = "DAC WAVEFORMS";

//returns the value (0 to WAVE_PEAK) of a point of the period
static uint8_t wave_point(int i, int points)
{
    float x = (float)i / points;            //position in the period, from 0 to 1
    float y;                                //value, from 0 to 1

#if CONFIG_WAVE_SINE
    y = (sinf(2.0f * (float)M_PI * x) + 1.0f) / 2.0f;
#elif CONFIG_WAVE_TRIANGLE
    y = (x < 0.5f) ? 2.0f * x : 2.0f * (1.0f - x);
#else                                       //sawtooth
    y = x;
#endif
    return (uint8_t)(y * WAVE_PEAK + 0.5f);
}

void app_main(void)
{
    const int points = POINTS_PER_PERIOD;

    uint8_t *wave = malloc(points);
    if (wave == NULL)
    {
        ESP_LOGE(TAG, "Not enough memory");
        return;
    }
    for (int i = 0; i < points; i++)
    {
        wave[i] = wave_point(i, points);
    }

    dac_continuous_handle_t dac;
    dac_continuous_config_t config = {
        .chan_mask = DAC_CHANNEL_MASK_CH1,
        .desc_num = 8,
        .buf_size = 2048,
        .freq_hz = WAVE_FREQ_HZ * points,   //points per second
        .offset = 0,
        .clk_src = DAC_DIGI_CLK_SRC_DEFAULT,
        .chan_mode = DAC_CHANNEL_MODE_SIMUL,
    };
    ESP_ERROR_CHECK(dac_continuous_new_channels(&config, &dac));
    ESP_ERROR_CHECK(dac_continuous_enable(dac));

    //the DMA repeats the period, without using the CPU
    ESP_ERROR_CHECK(dac_continuous_write_cyclically(dac, wave, points, NULL));
    free(wave);                             //the driver has its own copy

    ESP_LOGI(TAG, "GPIO%d: %d Hz, peak %d of 255, %d points per period", DAC_GPIO, WAVE_FREQ_HZ, WAVE_PEAK, points);
}
