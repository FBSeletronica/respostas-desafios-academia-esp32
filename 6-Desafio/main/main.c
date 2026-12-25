/******************************************************************************
* Challenge 6 - Smart Plug
* Two plugs controlled by the ESP RainMaker app, by local buttons and by a time limit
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
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "esp_rmaker_core.h"
#include "esp_rmaker_standard_types.h"
#include "esp_rmaker_standard_params.h"
#include "esp_rmaker_schedule.h"
#include "esp_rmaker_scenes.h"
#include "esp_rmaker_ota.h"
#include "app_network.h"

#include "plug.h"

#define LIMIT_PARAM_NAME    "Time limit (min)"
#define LIMIT_PARAM_TYPE    "custom.param.time-limit"
#define LIMIT_MAX_MIN       240

static const char *TAG = "smart_plug";

static const char *plug_names[PLUG_COUNT] = { "Plug 1", "Plug 2" };
static esp_rmaker_device_t *devices[PLUG_COUNT];

/* Command from the app, a schedule or a scene. Also called at startup, with the
 * values saved in the flash, because the parameters use PROP_FLAG_PERSIST.
 */
static esp_err_t write_cb(const esp_rmaker_device_t *device, const esp_rmaker_param_t *param,
                          const esp_rmaker_param_val_t val, void *priv_data, esp_rmaker_write_ctx_t *ctx)
{
    int index = (int)priv_data;
    const char *type = esp_rmaker_param_get_type(param);

    if (ctx) {
        ESP_LOGI(TAG, "%s: request via %s", plug_names[index], esp_rmaker_device_cb_src_to_str(ctx->src));
    }

    if (strcmp(type, ESP_RMAKER_PARAM_POWER) == 0) {
        plug_set(index, val.val.b);
    } else if (strcmp(type, LIMIT_PARAM_TYPE) == 0) {
        plug_set_limit(index, val.val.i);
    } else {
        return ESP_OK;  // The name is updated by RainMaker
    }

    return esp_rmaker_param_update(param, val);
}

/* The plug changed because of the button or of the time limit */
static void plug_event(int index, plug_event_t event, bool on)
{
    if (devices[index] == NULL) {
        return;
    }

    esp_rmaker_param_t *power = esp_rmaker_device_get_param_by_type(devices[index], ESP_RMAKER_PARAM_POWER);
    esp_rmaker_param_update_and_report(power, esp_rmaker_bool(on));

    if (event == PLUG_EVENT_TIMEOUT) {
        char text[ESP_RMAKER_MAX_ALERT_LEN];
        snprintf(text, sizeof(text), "%s: desligada pelo limite de tempo", plug_names[index]);
        esp_rmaker_raise_alert(text);
    }
}

static esp_rmaker_device_t *create_plug_device(int index)
{
    esp_rmaker_device_t *device = esp_rmaker_device_create(plug_names[index], ESP_RMAKER_DEVICE_OUTLET, (void *)index);

    /* Before the parameters: the saved values are sent to this callback */
    esp_rmaker_device_add_cb(device, write_cb, NULL);
    esp_rmaker_device_add_param(device, esp_rmaker_name_param_create(ESP_RMAKER_DEF_NAME_PARAM, plug_names[index]));

    /* The limit comes first, so it is already set when the saved state turns the plug on */
    esp_rmaker_param_t *limit = esp_rmaker_param_create(LIMIT_PARAM_NAME, LIMIT_PARAM_TYPE, esp_rmaker_int(0),
                                                        PROP_FLAG_READ | PROP_FLAG_WRITE | PROP_FLAG_PERSIST);
    esp_rmaker_param_add_ui_type(limit, ESP_RMAKER_UI_SLIDER);
    esp_rmaker_param_add_bounds(limit, esp_rmaker_int(0), esp_rmaker_int(LIMIT_MAX_MIN), esp_rmaker_int(1));
    esp_rmaker_device_add_param(device, limit);

    esp_rmaker_param_t *power = esp_rmaker_param_create(ESP_RMAKER_DEF_POWER_NAME, ESP_RMAKER_PARAM_POWER, esp_rmaker_bool(false),
                                                        PROP_FLAG_READ | PROP_FLAG_WRITE | PROP_FLAG_PERSIST);
    esp_rmaker_param_add_ui_type(power, ESP_RMAKER_UI_TOGGLE);
    esp_rmaker_device_add_param(device, power);
    esp_rmaker_device_assign_primary_param(device, power);

    return device;
}

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    /* The buttons work even before the board is connected */
    plug_init(plug_event);

    app_network_init();

    esp_rmaker_config_t rainmaker_cfg = {
        .enable_time_sync = true,   // Needed by the schedules
    };
    esp_rmaker_node_t *node = esp_rmaker_node_init(&rainmaker_cfg, "Smart Plug", "Outlet");
    if (!node) {
        ESP_LOGE(TAG, "Could not initialise the node");
        vTaskDelay(pdMS_TO_TICKS(5000));
        abort();
    }

    for (int i = 0; i < PLUG_COUNT; i++) {
        devices[i] = create_plug_device(i);
        esp_rmaker_node_add_device(node, devices[i]);
    }

    esp_rmaker_ota_enable_default();
    esp_rmaker_timezone_service_enable();
    esp_rmaker_schedule_enable();
    esp_rmaker_scenes_enable();

    esp_rmaker_start();

    err = app_network_start(POP_TYPE_RANDOM);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Could not start the Wi-Fi");
        vTaskDelay(pdMS_TO_TICKS(5000));
        abort();
    }
}
