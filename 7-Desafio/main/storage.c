/******************************************************************************
* Challenge 7 - Battery Data Logger
* Readings that could not be sent, saved in the flash (SPIFFS)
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
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include "esp_log.h"
#include "esp_spiffs.h"

#include "storage.h"

#define FILE_PATH       "/storage/pending.bin"
#define FILE_MAX_SIZE   (128 * 1024)    // More than 5000 readings

static const char *TAG = "storage";

esp_err_t storage_mount(void)
{
    esp_vfs_spiffs_conf_t config = {
        .base_path = "/storage",
        .partition_label = "storage",
        .max_files = 2,
        .format_if_mount_failed = true,
    };
    esp_err_t err = esp_vfs_spiffs_register(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Could not mount the partition: %s", esp_err_to_name(err));
    }
    return err;
}

void storage_unmount(void)
{
    esp_vfs_spiffs_unregister("storage");
}

esp_err_t storage_append(const sample_t *samples, size_t count)
{
    struct stat info;
    if (stat(FILE_PATH, &info) == 0 && info.st_size + count * sizeof(sample_t) > FILE_MAX_SIZE) {
        ESP_LOGE(TAG, "File full: the new readings were lost");
        return ESP_ERR_NO_MEM;
    }

    FILE *file = fopen(FILE_PATH, "ab");
    if (file == NULL) {
        ESP_LOGE(TAG, "Could not open %s", FILE_PATH);
        return ESP_FAIL;
    }
    size_t written = fwrite(samples, sizeof(sample_t), count, file);
    if (fclose(file) != 0 || written != count) {
        ESP_LOGE(TAG, "Could not write the readings");
        return ESP_FAIL;
    }
    return ESP_OK;
}

size_t storage_read(size_t first, sample_t *samples, size_t max)
{
    FILE *file = fopen(FILE_PATH, "rb");
    if (file == NULL) {
        return 0;   // Nothing saved
    }
    size_t count = 0;
    if (fseek(file, first * sizeof(sample_t), SEEK_SET) == 0) {
        count = fread(samples, sizeof(sample_t), max, file);
    }
    fclose(file);
    return count;
}

void storage_clear(void)
{
    unlink(FILE_PATH);
}
