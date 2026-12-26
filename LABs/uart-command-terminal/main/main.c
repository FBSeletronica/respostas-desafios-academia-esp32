/******************************************************************************
* LAB - UART Command Terminal
* Controls the board with text commands sent by UART0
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
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_err.h"
#include "esp_timer.h"

#define LED_PIN      12

#define PORT         UART_NUM_0
#define TX_PIN       43
#define RX_PIN       44
#define BAUD_RATE    115200
#define RX_BUF_SIZE  1024

#define LINE_SIZE    33         //32 characters + the null character

static bool led_on = false;

static void reply(const char *text)
{
    uart_write_bytes(PORT, text, strlen(text));
    uart_write_bytes(PORT, "\r\n", 2);
}

static void set_led(bool on)
{
    led_on = on;
    gpio_set_level(LED_PIN, on);
}

static void run_command(const char *command)
{
    if (strcasecmp(command, "LED ON") == 0)         //accepts upper and lower case
    {
        set_led(true);
        reply("OK");
    }
    else if (strcasecmp(command, "LED OFF") == 0)
    {
        set_led(false);
        reply("OK");
    }
    else if (strcasecmp(command, "STATUS") == 0)
    {
        char text[48];
        snprintf(text, sizeof(text), "LED %s, %" PRId64 " s", led_on ? "ON" : "OFF", esp_timer_get_time() / 1000000);
        reply(text);
    }
    else
    {
        reply("ERRO: comando desconhecido");
    }
}

//receives one character at a time and runs the command when the line ends
static void process_char(char c)
{
    static char line[LINE_SIZE];
    static size_t length = 0;
    static bool too_long = false;

    if (c == '\r' || c == '\n')
    {
        if (too_long)
        {
            reply("ERRO: comando desconhecido");
        }
        else if (length > 0)                        //ignores empty lines and the second character of "\r\n"
        {
            line[length] = '\0';
            run_command(line);
        }
        length = 0;
        too_long = false;
    }
    else if (c == '\b' || c == 0x7F)                //backspace
    {
        if (length > 0)
        {
            length--;
        }
    }
    else if (length < LINE_SIZE - 1)
    {
        line[length++] = c;
    }
    else
    {
        too_long = true;                            //discards the rest of the line
    }
}

void app_main(void)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    uart_config_t config = {
        .baud_rate = BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(PORT, RX_BUF_SIZE, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(PORT, &config));
    ESP_ERROR_CHECK(uart_set_pin(PORT, TX_PIN, RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    reply("Commands: LED ON, LED OFF, STATUS");

    while (true)
    {
        uint8_t data[64];
        int count = uart_read_bytes(PORT, data, sizeof(data), pdMS_TO_TICKS(20));
        for (int i = 0; i < count; i++)
        {
            process_char(data[i]);
        }
    }
}
