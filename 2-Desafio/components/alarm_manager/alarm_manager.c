#include "alarm_manager.h"
#include "nvs_storage.h"
#include "buzzer_manager.h"
#include "led_rgb.h"
#include "ntp_manager.h"
#include "event_log.h"
#include "alarm_audio_manager.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "time.h"
#include <string.h>
#include <stdio.h>

#define CHECK_INTERVAL_MS (1000) // Verifica alarmes a cada 1 segundo
#define BUZZER_ALARM_DURATION_MS (3000) // Duração padrão da melodia

static const char *TAG = "ALARM_MANAGER";

// Definições internas
static alarm_t alarm_list[MAX_ALARMS];
static int num_alarms = 0;
static int last_checked_minute = -1; // Minuto da semana já verificado
static volatile bool alarms_enabled = true;
static SemaphoreHandle_t list_mutex = NULL; // A lista é usada por mais de uma task

// Melodia do buzzer para cada opção da página web
static const buzzer_melody_t web_melodies[] = {
    [ALARM_AUDIO_TYPE_NORMAL] = BUZZER_MELODY_NORMAL,
    [ALARM_AUDIO_TYPE_INTERVAL] = BUZZER_MELODY_BEEP,
    [ALARM_AUDIO_TYPE_EMERGENCY] = BUZZER_MELODY_ALARM,
    [ALARM_AUDIO_TYPE_SPECIAL] = BUZZER_MELODY_SPECIAL,
};

static void trigger_alarm(const alarm_t *alarm)
{
    char text[48];
    snprintf(text, sizeof(text), "Alarme %02d:%02d", alarm->hour, alarm->minute);
    ESP_LOGI(TAG, "%s", text);
    event_log_add(text);

    alarm_audio_manager_play((alarm_audio_type_t)alarm->melody);

    // Toca melodia se o buzzer estiver livre
    if (!buzzer_manager_is_playing()) {
        buzzer_manager_play(web_melodies[alarm->melody], BUZZER_ALARM_DURATION_MS);
    } else {
        ESP_LOGW(TAG, "Buzzer ocupado. Alarme não pode tocar.");
    }

    led_rgb_set_color(0, 255, 0);
    vTaskDelay(pdMS_TO_TICKS(1000));
    led_rgb_set_color(0, 0, 0);
}

static void check_alarms(void)
{
    if (!alarms_enabled) {
        return;
    }

    if (!ntp_manager_is_time_synced()) {
        return;
    }

    struct tm now;
    if (!ntp_manager_get_time(&now)) {
        ESP_LOGW(TAG, "Erro ao obter horário atual.");
        return;
    }

    // Verifica cada minuto da semana uma única vez
    int minute_of_week = (now.tm_wday * 24 + now.tm_hour) * 60 + now.tm_min;
    if (minute_of_week == last_checked_minute) {
        return;
    }
    last_checked_minute = minute_of_week;

    ESP_LOGI(TAG, "Verificando alarmes para %02d:%02d, Dia %d", now.tm_hour, now.tm_min, now.tm_wday);

    alarm_t alarm;
    for (int i = 0; alarm_manager_get_alarm(i, &alarm); i++) {
        if (alarm.hour == now.tm_hour &&
            alarm.minute == now.tm_min &&
            alarm.weekday == now.tm_wday) {
            trigger_alarm(&alarm);
            return;
        }
    }
}

static void alarm_manager_task(void *param)
{
    while (1) {
        check_alarms();
        vTaskDelay(pdMS_TO_TICKS(CHECK_INTERVAL_MS));
    }
}

void alarm_manager_init(void)
{
    ESP_LOGI(TAG, "Inicializando Alarm Manager...");

    list_mutex = xSemaphoreCreateMutex();
    alarm_manager_reload();

    xTaskCreate(alarm_manager_task, "alarm_manager_task", 6144, NULL, 5, NULL);
}

// Lê de novo a lista salva na NVS. Chame depois de salvar ou apagar alarmes
void alarm_manager_reload(void)
{
    xSemaphoreTake(list_mutex, portMAX_DELAY);
    num_alarms = nvs_storage_load_alarms(alarm_list, MAX_ALARMS);
    ESP_LOGI(TAG, "Carregados %d alarmes.", num_alarms);
    xSemaphoreGive(list_mutex);
}

void alarm_manager_set_enabled(bool enabled)
{
    alarms_enabled = enabled;
    event_log_add(enabled ? "Alarmes ativados" : "Alarmes desativados");
}

bool alarm_manager_is_enabled(void)
{
    return alarms_enabled;
}

int alarm_manager_count(void)
{
    return num_alarms;
}

bool alarm_manager_get_alarm(int index, alarm_t *alarm)
{
    bool found = false;
    xSemaphoreTake(list_mutex, portMAX_DELAY);
    if (index >= 0 && index < num_alarms) {
        *alarm = alarm_list[index];
        found = true;
    }
    xSemaphoreGive(list_mutex);
    return found;
}
