/******************************************************************************
* LAB - OLED Display
* Shows messages and an image on the SSD1306 display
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
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "ssd1306.h"

static const char *TAG = "OLED DISPLAY";

#define HEART_WIDTH  16     //multiple of 8
#define HEART_HEIGHT 16

//each line has 16 pixels (2 bytes). 1 = pixel on
static const uint8_t heart[] = {
    0b00000000, 0b00000000,
    0b00111100, 0b00111100,
    0b01111110, 0b01111110,
    0b11111111, 0b11111111,
    0b11111111, 0b11111111,
    0b11111111, 0b11111111,
    0b11111111, 0b11111111,
    0b01111111, 0b11111110,
    0b01111111, 0b11111110,
    0b00111111, 0b11111100,
    0b00011111, 0b11111000,
    0b00001111, 0b11110000,
    0b00000111, 0b11100000,
    0b00000011, 0b11000000,
    0b00000001, 0b10000000,
    0b00000000, 0b00000000,
};

static void show_text(SSD1306_t *dev, int line, const char *text, bool invert)
{
    ssd1306_display_text(dev, line, text, strlen(text), invert);
}

void app_main(void)
{
    static SSD1306_t dev;       //has the copy of the screen, so it does not go on the stack
    char text[24];              //the display shows the first 16 characters

    ESP_LOGI(TAG, "SDA: GPIO%d, SCL: GPIO%d", CONFIG_SDA_GPIO, CONFIG_SCL_GPIO);
    i2c_master_init(&dev, CONFIG_SDA_GPIO, CONFIG_SCL_GPIO, CONFIG_RESET_GPIO);
    ssd1306_init(&dev, 128, 64);
    ssd1306_contrast(&dev, 0xff);

    int counter = 0;
    while (true)
    {
        //screen 1: messages
        ssd1306_clear_screen(&dev, false);
        show_text(&dev, 0, " Academia ESP32 ", true);
        show_text(&dev, 2, "Hello, OLED!", false);
        snprintf(text, sizeof(text), "Counter: %d", counter++);
        show_text(&dev, 4, text, false);
        vTaskDelay(pdMS_TO_TICKS(3000));

        //screen 2: image
        ssd1306_clear_screen(&dev, false);
        for (int x = 8; x <= 104; x += 24)
        {
            ssd1306_bitmaps(&dev, x, 24, heart, HEART_WIDTH, HEART_HEIGHT, false);
            vTaskDelay(pdMS_TO_TICKS(300));
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
