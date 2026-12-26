/******************************************************************************
* LAB - Custom Partitions
* Uses a custom partition table and lists its partitions
*
* This code is a solution for a lab of the course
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
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_partition.h"
#include "esp_log.h"

static const char *TAG = "PARTITIONS";

static void list_partitions(void)
{
    uint32_t used = 0;

    ESP_LOGI(TAG, "%-10s %-5s %-8s %-10s %s", "Name", "Type", "Subtype", "Offset", "Size");

    esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, NULL);
    while (it != NULL)
    {
        const esp_partition_t *part = esp_partition_get(it);
        ESP_LOGI(TAG, "%-10s %-5s 0x%02x     0x%06" PRIx32 "   %" PRIu32 " KB", part->label,
                 part->type == ESP_PARTITION_TYPE_APP ? "app" : "data", part->subtype,
                 part->address, part->size / 1024);
        used += part->size;
        it = esp_partition_next(it);                //releases the iterator at the end of the list
    }
    ESP_LOGI(TAG, "Total: %" PRIu32 " KB", used / 1024);
}

void app_main(void)
{
    while (true)
    {
        list_partitions();
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
