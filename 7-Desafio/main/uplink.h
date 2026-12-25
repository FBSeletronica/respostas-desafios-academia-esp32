/******************************************************************************
* Challenge 7 - Battery Data Logger
* Wi-Fi, time and MQTT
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
#include <stddef.h>
#include "esp_err.h"
#include "sensors.h"

/* Turn on the Wi-Fi, update the clock and connect to the broker */
esp_err_t uplink_connect(void);

/* Publish the readings and wait for the confirmation of the broker */
esp_err_t uplink_send(const sample_t *samples, size_t count);

/* Turn everything off. Must be called even if uplink_connect() fails */
void uplink_disconnect(void);
