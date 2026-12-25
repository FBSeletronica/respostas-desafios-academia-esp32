/******************************************************************************
* Challenge 7 - Battery Data Logger
* Reads the LDR (ADC1 channel 0, GPIO1 on the ESP32-S2) and the internal temperature sensor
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
#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "driver/temperature_sensor.h"

#include "sensors.h"

#define LDR_CHANNEL     ADC_CHANNEL_0
#define LDR_ATTEN       ADC_ATTEN_DB_12
#define ADC_READINGS    16

static const char *TAG = "sensors";

static esp_err_t create_calibration(adc_cali_handle_t *handle)
{
#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    adc_cali_curve_fitting_config_t config = {
        .unit_id = ADC_UNIT_1,
        .chan = LDR_CHANNEL,
        .atten = LDR_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    return adc_cali_create_scheme_curve_fitting(&config, handle);
#else
    adc_cali_line_fitting_config_t config = {
        .unit_id = ADC_UNIT_1,
        .atten = LDR_ATTEN,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    return adc_cali_create_scheme_line_fitting(&config, handle);
#endif
}

static void delete_calibration(adc_cali_handle_t handle)
{
#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    adc_cali_delete_scheme_curve_fitting(handle);
#else
    adc_cali_delete_scheme_line_fitting(handle);
#endif
}

static int read_light(void)
{
    adc_oneshot_unit_handle_t adc;
    adc_oneshot_unit_init_cfg_t unit_config = { .unit_id = ADC_UNIT_1 };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_config, &adc));

    adc_oneshot_chan_cfg_t channel_config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = LDR_ATTEN,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, LDR_CHANNEL, &channel_config));

    /* Average of some readings, to reduce the noise */
    int sum = 0;
    for (int i = 0; i < ADC_READINGS; i++) {
        int raw;
        ESP_ERROR_CHECK(adc_oneshot_read(adc, LDR_CHANNEL, &raw));
        sum += raw;
    }
    int value = sum / ADC_READINGS;

    adc_cali_handle_t calibration = NULL;
    if (create_calibration(&calibration) == ESP_OK) {
        adc_cali_raw_to_voltage(calibration, value, &value);
        delete_calibration(calibration);
    } else {
        ESP_LOGW(TAG, "ADC without calibration: using the raw value");
    }

    ESP_ERROR_CHECK(adc_oneshot_del_unit(adc));
    return value;
}

static int read_temperature(void)
{
    temperature_sensor_handle_t sensor;
    temperature_sensor_config_t config = TEMPERATURE_SENSOR_CONFIG_DEFAULT(-10, 80);
    ESP_ERROR_CHECK(temperature_sensor_install(&config, &sensor));
    ESP_ERROR_CHECK(temperature_sensor_enable(sensor));

    float celsius = 0;
    ESP_ERROR_CHECK(temperature_sensor_get_celsius(sensor, &celsius));

    ESP_ERROR_CHECK(temperature_sensor_disable(sensor));
    ESP_ERROR_CHECK(temperature_sensor_uninstall(sensor));
    return (int)(celsius * 10);
}

sample_t sensors_read(void)
{
    sample_t sample = {
        .light_mv = read_light(),
        .temperature = read_temperature(),
    };
    return sample;
}
