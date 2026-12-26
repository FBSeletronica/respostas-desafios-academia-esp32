#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>
#include "esp_err.h"

/* What the user sets in the setup page. The sizes include the null character */
typedef struct {
    char ssid[33];
    char password[65];
    char device[33];        // Shown in the notification
    char broker[97];
    char topic[97];
} settings_t;

/* Loads from the NVS. The fields never saved receive the default value */
void settings_load(settings_t *settings);

esp_err_t settings_save(const settings_t *settings);

/* The setup was done at least once */
bool settings_are_valid(const settings_t *settings);

#endif // SETTINGS_H
