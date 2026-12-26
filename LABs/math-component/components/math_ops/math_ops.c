#include <stddef.h>
#include "math_ops.h"

float math_ops_add(float a, float b)
{
    return a + b;
}

float math_ops_subtract(float a, float b)
{
    return a - b;
}

float math_ops_multiply(float a, float b)
{
    return a * b;
}

esp_err_t math_ops_divide(float a, float b, float *result)
{
    if (b == 0.0f || result == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }
    *result = a / b;
    return ESP_OK;
}
