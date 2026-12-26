#ifndef WIFI_H
#define WIFI_H

#include "esp_err.h"

//connects to the network set in menuconfig and waits for the IP address.
//Returns ESP_FAIL after the maximum number of retries
esp_err_t wifi_connect(void);

#endif // WIFI_H
