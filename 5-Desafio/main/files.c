/******************************************************************************
* Challenge 5 - Updates with Version Detection
* SPIFFS partition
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
#include <string.h>
#include "esp_log.h"
#include "esp_spiffs.h"

#include "files.h"

#define LABEL "storage"

static const char *TAG = "files";

esp_err_t files_mount(void)
{
    esp_vfs_spiffs_conf_t config = {
        .base_path = FILES_MOUNT_POINT,
        .partition_label = LABEL,
        .max_files = 4,
    };
    esp_err_t err = esp_vfs_spiffs_register(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "SPIFFS not mounted: %s", esp_err_to_name(err));
    }
    return err;
}

void files_unmount(void)
{
    if (esp_spiffs_mounted(LABEL)) {
        esp_vfs_spiffs_unregister(LABEL);
    }
}

const esp_partition_t *files_partition(void)
{
    return esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, LABEL);
}

void files_get_version(char *version, size_t size)
{
    strlcpy(version, "none", size);
    FILE *file = fopen(FILES_MOUNT_POINT "/version.txt", "r");
    if (file == NULL) {
        return;
    }
    if (fgets(version, size, file) != NULL) {
        version[strcspn(version, "\r\n")] = '\0';
    }
    fclose(file);
}
