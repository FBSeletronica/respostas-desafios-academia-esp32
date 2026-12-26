/******************************************************************************
* Challenge 4 - Smart Doorbell
* Messages on the OLED display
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
#include <stdbool.h>
#include <string.h>
#include "sdkconfig.h"
#include "ssd1306.h"

#include "screen.h"

static SSD1306_t display;
static bool ready;

static void init_once(void)
{
    if (!ready) {
        i2c_master_init(&display, CONFIG_SDA_GPIO, CONFIG_SCL_GPIO, CONFIG_RESET_GPIO);
        ssd1306_init(&display, 128, 64);
        ssd1306_contrast(&display, 0xff);
        ready = true;
    }
}

void screen_show(const char *line1, const char *line2, const char *line3, const char *line4)
{
    const char *lines[SCREEN_LINES] = { line1, line2, line3, line4 };

    init_once();
    ssd1306_clear_screen(&display, false);
    for (int i = 0; i < SCREEN_LINES; i++) {
        if (lines[i] != NULL) {
            ssd1306_display_text(&display, i * 2, lines[i], strlen(lines[i]), false);
        }
    }
    ssd1306_display_on(&display);
}

void screen_off(void)
{
    if (ready) {
        ssd1306_display_off(&display);
    }
}
