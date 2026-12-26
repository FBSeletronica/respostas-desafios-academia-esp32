/******************************************************************************
* Challenge 5 - Updates with Version Detection
* Starts the update page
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
#include "esp_err.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "files.h"
#include "version.h"
#include "web.h"
#include "wifi.h"

static const char *TAG = "main";

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    version_check();
    files_mount();              // The firmware works without the files

    wifi_connect();
    web_start();

    /* The board can be updated again, so this firmware works. If it never gets here,
     * the next restart goes back to the previous one */
    version_confirm();
    ESP_LOGI(TAG, "Open the IP address of the board in the browser");
}
