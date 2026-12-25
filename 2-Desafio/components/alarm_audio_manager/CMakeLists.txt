idf_component_register(SRCS "alarm_audio_manager.c"
                    INCLUDE_DIRS "include"
                    REQUIRES esp_driver_dac vfs spiffs
                    )
