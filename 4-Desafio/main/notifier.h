#ifndef NOTIFIER_H
#define NOTIFIER_H

#include <stdint.h>
#include "esp_err.h"
#include "settings.h"

/* Connects to the Wi-Fi, publishes the notification by MQTT and turns the Wi-Fi off.
 * Returns ESP_OK only if the broker confirmed the message.
 */
esp_err_t notifier_send(const settings_t *settings, uint32_t ring_count);

#endif // NOTIFIER_H
