#include <inttypes.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/touch_pad.h"
#include "esp_sleep.h"
#include "esp_log.h"
#include "touch_wakeup.h"

static const char *TAG = "touch";

#if CONFIG_IDF_TARGET_ESP32

#define TOUCH_PAD TOUCH_PAD_NUM9

static uint16_t threshold;

static bool is_touched(void)
{
    uint16_t value = 0;
    touch_pad_read(TOUCH_PAD, &value);
    return value < threshold;                       //the reading goes down with the touch
}

static void touch_configure(void)
{
    ESP_ERROR_CHECK(touch_pad_init());
    //the touch wakeup needs the measurements controlled by the timer
    ESP_ERROR_CHECK(touch_pad_set_fsm_mode(TOUCH_FSM_MODE_TIMER));
    ESP_ERROR_CHECK(touch_pad_set_voltage(TOUCH_HVOLT_2V4, TOUCH_LVOLT_0V5, TOUCH_HVOLT_ATTEN_1V));
    ESP_ERROR_CHECK(touch_pad_config(TOUCH_PAD, 0));
    vTaskDelay(pdMS_TO_TICKS(200));

    uint32_t sum = 0;
    const int readings = 32;
    for (int i = 0; i < readings; i++)
    {
        uint16_t value = 0;
        touch_pad_read(TOUCH_PAD, &value);
        sum += value;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    uint32_t average = sum / readings;
    threshold = average * 2 / 3;
    ESP_ERROR_CHECK(touch_pad_config(TOUCH_PAD, threshold));
    ESP_LOGI(TAG, "Without touch: %" PRIu32 ", threshold: %u", average, threshold);
}

#else   //ESP32-S2 and ESP32-S3

#define TOUCH_PAD TOUCH_PAD_NUM7

static uint32_t baseline;
static uint32_t threshold;

static bool is_touched(void)
{
    uint32_t value = 0;
    touch_pad_sleep_channel_read_smooth(TOUCH_PAD, &value);
    return value > baseline + threshold;            //the reading goes up with the touch
}

static void touch_configure(void)
{
    ESP_ERROR_CHECK(touch_pad_init());
    ESP_ERROR_CHECK(touch_pad_config(TOUCH_PAD));

    //removes the noise measured by the internal channel 0
    touch_pad_denoise_t denoise = {
        .grade = TOUCH_PAD_DENOISE_BIT4,
        .cap_level = TOUCH_PAD_DENOISE_CAP_L4,
    };
    ESP_ERROR_CHECK(touch_pad_denoise_set_config(&denoise));
    ESP_ERROR_CHECK(touch_pad_denoise_enable());

    touch_filter_config_t filter = {
        .mode = TOUCH_PAD_FILTER_IIR_16,
        .debounce_cnt = 1,
        .noise_thr = 0,
        .jitter_step = 4,
        .smh_lvl = TOUCH_PAD_SMOOTH_IIR_2,
    };
    ESP_ERROR_CHECK(touch_pad_filter_set_config(&filter));
    ESP_ERROR_CHECK(touch_pad_filter_enable());

    //only one channel works during sleep
    ESP_ERROR_CHECK(touch_pad_sleep_channel_enable(TOUCH_PAD, true));
    ESP_ERROR_CHECK(touch_pad_sleep_channel_enable_proximity(TOUCH_PAD, false));
    ESP_ERROR_CHECK(touch_pad_sleep_channel_set_work_time(1000, TOUCH_PAD_MEASURE_CYCLE_DEFAULT));

    ESP_ERROR_CHECK(touch_pad_set_fsm_mode(TOUCH_FSM_MODE_TIMER));
    ESP_ERROR_CHECK(touch_pad_fsm_start());
    vTaskDelay(pdMS_TO_TICKS(500));

    ESP_ERROR_CHECK(touch_pad_sleep_channel_read_smooth(TOUCH_PAD, &baseline));
    threshold = baseline / 10;                      //wakes up when the reading goes up 10%
    ESP_ERROR_CHECK(touch_pad_sleep_set_threshold(TOUCH_PAD, threshold));
    ESP_LOGI(TAG, "Without touch: %" PRIu32 ", threshold: +%" PRIu32, baseline, threshold);
}

#endif

void touch_wakeup_init(void)
{
    touch_configure();
    ESP_ERROR_CHECK(esp_sleep_enable_touchpad_wakeup());
    //keeps the touch peripheral on during sleep
    ESP_ERROR_CHECK(esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON));
}

void touch_wait_release(void)
{
    while (is_touched())
    {
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
