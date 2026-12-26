#ifndef PROVISIONING_H
#define PROVISIONING_H

#include "esp_err.h"
#include "settings.h"

/* Creates a Wi-Fi network with a setup page and waits for the user.
 * Returns ESP_OK if the settings were saved, or ESP_ERR_TIMEOUT.
 * Restart the board after it.
 */
esp_err_t provisioning_run(settings_t *settings);

#endif // PROVISIONING_H
