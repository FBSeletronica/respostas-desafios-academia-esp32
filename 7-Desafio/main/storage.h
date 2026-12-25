/******************************************************************************
* Challenge 7 - Battery Data Logger
* Readings that could not be sent, saved in the flash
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

/* Mount the partition. Called only when the flash is needed */
esp_err_t storage_mount(void);
void storage_unmount(void);

/* Add readings to the end of the file */
esp_err_t storage_append(const sample_t *samples, size_t count);

/* Read up to max readings, starting at position first. Returns how many were read */
size_t storage_read(size_t first, sample_t *samples, size_t max);

/* Erase the file. Called after all the readings were sent */
void storage_clear(void);
