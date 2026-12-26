/*
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 */

/* Includes */
#include "button.h"
#include "common.h"
#include "led.h"
#include "driver/gpio.h"

static void button_task(void *arg) {
    int last_level = 1;     /* 1 = released, because of the pull-up */

    while (true) {
        int level = gpio_get_level(CONFIG_BUTTON_GPIO);
        if (last_level == 1 && level == 0) {
            led_toggle_and_notify();
        }
        last_level = level;
        vTaskDelay(pdMS_TO_TICKS(50));      /* also filters the bounce */
    }
}

void button_init(void) {
    gpio_reset_pin(CONFIG_BUTTON_GPIO);
    gpio_set_direction(CONFIG_BUTTON_GPIO, GPIO_MODE_INPUT);
    gpio_set_pull_mode(CONFIG_BUTTON_GPIO, GPIO_PULLUP_ONLY);
    xTaskCreate(button_task, "button", 3072, NULL, 4, NULL);
}
