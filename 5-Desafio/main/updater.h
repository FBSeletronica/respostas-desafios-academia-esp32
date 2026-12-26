#ifndef UPDATER_H
#define UPDATER_H

#include "catalog.h"
#include "esp_err.h"

typedef enum {
    UPDATER_IDLE,
    UPDATER_RUNNING,
    UPDATER_DONE,           // Files: ready to use. Firmware: the board is about to restart
    UPDATER_FAILED,
} updater_state_t;

/* Starts the update in another task. Returns ESP_ERR_INVALID_STATE if one is already running */
esp_err_t updater_start(const update_t *update);

updater_state_t updater_state(void);

/* Text for the user: what happened in the last update */
const char *updater_message(void);

/* Downloaded part of the file, from 0 to 100 */
int updater_progress(void);

#endif // UPDATER_H
