#ifndef MATH_OPS_H
#define MATH_OPS_H

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Returns a + b */
float math_ops_add(float a, float b);

/** Returns a - b */
float math_ops_subtract(float a, float b);

/** Returns a * b */
float math_ops_multiply(float a, float b);

/**
 * Divides a by b
 *
 * @param a       dividend
 * @param b       divisor
 * @param result  receives a / b. It is not changed in case of error
 *
 * @return ESP_OK, or ESP_ERR_INVALID_ARG if b is zero or result is NULL
 */
esp_err_t math_ops_divide(float a, float b, float *result);

#ifdef __cplusplus
}
#endif

#endif // MATH_OPS_H
