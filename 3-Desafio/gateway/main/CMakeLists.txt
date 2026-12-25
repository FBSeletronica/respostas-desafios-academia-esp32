set(requirements common device_registry espnow_manager mqtt_manager wifi_manager)

# ESP-IDF 5.x: cJSON is part of ESP-IDF
# ESP-IDF 6.x: cJSON comes from the component registry (see idf_component.yml)
if(IDF_VERSION_MAJOR LESS 6)
    list(APPEND requirements json)
endif()

idf_component_register(SRCS "gateway.c"
                       INCLUDE_DIRS "."
                       REQUIRES ${requirements})
