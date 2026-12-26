#ifndef DOWNLOAD_H
#define DOWNLOAD_H

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

/* Called once, before the data, with the size of the file (-1 if the server does not tell) */
typedef esp_err_t (*download_start_cb_t)(int64_t size, void *arg);

/* Called for each part of the file. Any error stops the download */
typedef esp_err_t (*download_data_cb_t)(const uint8_t *data, size_t size, void *arg);

/* Downloads a file from the update server. on_start can be NULL */
esp_err_t download(const char *file, download_start_cb_t on_start, download_data_cb_t on_data, void *arg);

#endif // DOWNLOAD_H
