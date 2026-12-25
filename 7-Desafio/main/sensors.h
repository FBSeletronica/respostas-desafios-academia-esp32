/******************************************************************************
* Challenge 7 - Battery Data Logger
* Reading of the sensors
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
#pragma once
#include <stdint.h>

/* One reading. It is saved in the RTC memory and in the flash */
typedef struct {
    int64_t time;           // Seconds since 1970. 0 = the time was not known
    int32_t light_mv;       // LDR voltage, in mV
    int32_t temperature;    // Chip temperature, in tenths of degree Celsius
} sample_t;

/* Read all the sensors */
sample_t sensors_read(void);
