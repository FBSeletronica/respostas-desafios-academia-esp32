/******************************************************************************
* LAB - Math Component
* Uses a component with the four basic operations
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
#include "esp_log.h"
#include "math_ops.h"

static const char *TAG = "MATH COMPONENT";

static void show_operations(float a, float b)
{
    float quotient;

    ESP_LOGI(TAG, "%.2f + %.2f = %.2f", a, b, math_ops_add(a, b));
    ESP_LOGI(TAG, "%.2f - %.2f = %.2f", a, b, math_ops_subtract(a, b));
    ESP_LOGI(TAG, "%.2f * %.2f = %.2f", a, b, math_ops_multiply(a, b));

    esp_err_t err = math_ops_divide(a, b, &quotient);
    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "%.2f / %.2f = %.2f", a, b, quotient);
    }
    else
    {
        ESP_LOGE(TAG, "%.2f / %.2f: %s", a, b, esp_err_to_name(err));
    }
}

void app_main(void)
{
    while (true)
    {
        show_operations(10.0f, 4.0f);
        show_operations(7.5f, 0.0f);        //division by zero: the component returns an error
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
