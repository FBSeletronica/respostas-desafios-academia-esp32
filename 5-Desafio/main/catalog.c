/******************************************************************************
* Challenge 5 - Updates with Version Detection
* List of the updates available on the server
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
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "esp_log.h"

#include "catalog.h"
#include "download.h"

#define MAX_SIZE    8192

static const char *TAG = "catalog";

static const char *type_names[] = {
    [UPDATE_FIRMWARE] = "firmware",
    [UPDATE_DELTA] = "delta",
    [UPDATE_FILES] = "files",
};

static update_t updates[CATALOG_MAX];
static int update_count;

typedef struct {
    char text[MAX_SIZE + 1];
    size_t length;
} buffer_t;

static esp_err_t store(const uint8_t *data, size_t size, void *arg)
{
    buffer_t *buffer = arg;
    if (buffer->length + size > MAX_SIZE) {
        return ESP_ERR_INVALID_SIZE;
    }
    memcpy(buffer->text + buffer->length, data, size);
    buffer->length += size;
    return ESP_OK;
}

static bool copy_text(const cJSON *item, const char *name, char *value, size_t size)
{
    const char *text = cJSON_GetStringValue(cJSON_GetObjectItem(item, name));
    return text != NULL && text[0] != '\0' && strlcpy(value, text, size) < size;
}

static bool parse_update(const cJSON *item, update_t *update)
{
    *update = (update_t) {0};

    const char *type = cJSON_GetStringValue(cJSON_GetObjectItem(item, "type"));
    int i = 0;
    while (type != NULL && i < sizeof(type_names) / sizeof(type_names[0]) && strcmp(type, type_names[i]) != 0) {
        i++;
    }
    if (type == NULL || i == sizeof(type_names) / sizeof(type_names[0])) {
        return false;
    }
    update->type = i;

    return copy_text(item, "version", update->version, sizeof(update->version))
           && copy_text(item, "file", update->file, sizeof(update->file))
           && (update->type != UPDATE_DELTA || copy_text(item, "from", update->from, sizeof(update->from)))
           && (update->type != UPDATE_FILES || copy_text(item, "sha256", update->sha256, sizeof(update->sha256)));
}

int catalog_download(void)
{
    buffer_t *buffer = calloc(1, sizeof(*buffer));
    if (buffer == NULL) {
        return -1;
    }

    cJSON *json = NULL;
    if (download("catalog.json", NULL, store, buffer) == ESP_OK) {
        json = cJSON_Parse(buffer->text);
        if (json == NULL) {
            ESP_LOGE(TAG, "Invalid catalog.json");
        }
    }
    free(buffer);
    if (json == NULL) {
        return -1;
    }

    update_count = 0;
    const cJSON *item;
    cJSON_ArrayForEach(item, cJSON_GetObjectItem(json, "updates")) {
        if (update_count == CATALOG_MAX) {
            ESP_LOGW(TAG, "Only the first %d updates are shown", CATALOG_MAX);
            break;
        }
        if (parse_update(item, &updates[update_count])) {
            update_count++;
        } else {
            ESP_LOGW(TAG, "Update ignored: missing or invalid field");
        }
    }
    cJSON_Delete(json);
    ESP_LOGI(TAG, "%d updates", update_count);
    return update_count;
}

const update_t *catalog_get(int index)
{
    return index >= 0 && index < update_count ? &updates[index] : NULL;
}

const char *catalog_type_name(update_type_t type)
{
    return type_names[type];
}

bool catalog_can_install(const update_t *update)
{
    return update->type != UPDATE_DELTA || strcmp(update->from, version_running()) == 0;
}
