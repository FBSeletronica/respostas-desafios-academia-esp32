#include "event_log.h"
#include "ntp_manager.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define EVENT_LOG_MAX_SIZE (16 * 1024) // Ao passar deste tamanho, o registro recomeça

static const char *TAG = "EVENT_LOG";

void event_log_add(const char *event)
{
    char date[24] = "sem hora";
    struct tm now;
    if (ntp_manager_get_time(&now)) {
        strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", &now);
    }
    ESP_LOGI(TAG, "%s - %s", date, event);

    struct stat st;
    bool restart = stat(EVENT_LOG_PATH, &st) == 0 && st.st_size > EVENT_LOG_MAX_SIZE;

    FILE *f = fopen(EVENT_LOG_PATH, restart ? "w" : "a");
    if (f == NULL) {
        ESP_LOGE(TAG, "Erro ao abrir %s", EVENT_LOG_PATH);
        return;
    }
    fprintf(f, "%s;%s\n", date, event);
    fclose(f);
}
