#pragma once

#define EVENT_LOG_PATH "/spiffs/events.csv"

/**
 * @brief Registra um evento com data e hora no SPIFFS e no log.
 */
void event_log_add(const char *event);
