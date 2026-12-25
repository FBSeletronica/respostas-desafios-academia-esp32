set(requirements nvs_storage alarm_manager event_log esp_http_server)

# ESP-IDF 5.x: cJSON is part of ESP-IDF
# ESP-IDF 6.x: cJSON comes from the component registry (see idf_component.yml)
if(IDF_VERSION_MAJOR LESS 6)
    list(APPEND requirements json)
endif()

idf_component_register(SRCS "web_server.c"
                       INCLUDE_DIRS "include"
                       REQUIRES ${requirements})
