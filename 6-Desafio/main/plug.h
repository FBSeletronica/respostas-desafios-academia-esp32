/******************************************************************************
* Challenge 6 - Smart Plug
* Relays, local buttons and time limit of the plugs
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
#include <stdbool.h>
#include <stdint.h>

#define PLUG_COUNT 2

typedef enum {
    PLUG_EVENT_BUTTON,      // The local button was pressed
    PLUG_EVENT_TIMEOUT,     // The plug reached the time limit
} plug_event_t;

/* Called when the plug changes by itself. The new state is already applied.
 * Runs in a task of its own, so it can publish messages.
 */
typedef void (*plug_event_cb_t)(int index, plug_event_t event, bool on);

/* Configure the relays and the buttons. Both plugs start turned off */
void plug_init(plug_event_cb_t callback);

/* Turn a plug on or off. Turning it on starts the time limit */
void plug_set(int index, bool on);

/* Time limit in minutes. 0 disables it */
void plug_set_limit(int index, int minutes);
