# Copy of https://github.com/nopnop2002/esp-idf-ssd1306 (commit 618e681)
idf_component_register(SRCS "ssd1306.c" "ssd1306_spi.c" "ssd1306_i2c_new.c"
                       PRIV_REQUIRES esp_driver_gpio
                       REQUIRES esp_driver_i2c esp_driver_spi
                       INCLUDE_DIRS ".")
