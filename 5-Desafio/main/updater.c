/******************************************************************************
* Challenge 5 - Updates with Version Detection
* Installs the full firmware, a delta or the files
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
#include <inttypes.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_app_desc.h"
#include "esp_delta_ota.h"
#include "esp_flash_partitions.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_system.h"

#include "download.h"
#include "files.h"
#include "updater.h"

#define SHA256_SIZE         32
#define SECTOR_SIZE         4096

/* Beginning of the patch file, created by tools/publish.py: magic number,
 * SHA-256 of the firmware it was created from and reserved bytes */
#define PATCH_HEADER_SIZE   64
#define PATCH_MAGIC         0xfccdde10

static const char *TAG = "updater";

static _Atomic updater_state_t state = UPDATER_IDLE;
static const char *volatile message = "";
static update_t current;

static volatile int64_t total_size;
static volatile int64_t received_size;

/* Everything the callbacks of the download need */
typedef struct {
    const esp_partition_t *partition;       // Where the update is written
    esp_ota_handle_t ota;
    esp_delta_ota_handle_t delta;
    uint8_t header[PATCH_HEADER_SIZE];
    size_t header_size;
    size_t offset;
} job_t;

/* Shows the reason and returns the error, to use with "return" */
static esp_err_t fail(esp_err_t err, const char *reason)
{
    message = reason;
    return err;
}

static esp_err_t on_start(int64_t size, void *arg)
{
    total_size = size;
    return ESP_OK;
}

/* ---------------------------- Full firmware ---------------------------- */

static esp_err_t write_firmware(const uint8_t *data, size_t size, void *arg)
{
    job_t *job = arg;
    received_size += size;
    return esp_ota_write(job->ota, data, size);
}

/* Prepares the partition that is not running */
static esp_err_t begin_firmware(job_t *job)
{
    job->partition = esp_ota_get_next_update_partition(NULL);
    if (job->partition == NULL) {
        return ESP_ERR_NOT_FOUND;
    }
    return esp_ota_begin(job->partition, OTA_WITH_SEQUENTIAL_WRITES, &job->ota);
}

/* Checks the new firmware and chooses it for the next start */
static esp_err_t finish_firmware(job_t *job)
{
    esp_err_t err = esp_ota_end(job->ota);  // Also checks the SHA-256 of the image
    if (err != ESP_OK) {
        return fail(err, "The new firmware is damaged");
    }

    esp_app_desc_t app;
    err = esp_ota_get_partition_description(job->partition, &app);
    if (err != ESP_OK || strcmp(app.project_name, esp_app_get_description()->project_name) != 0
            || strcmp(app.version, current.version) != 0) {
        return fail(ESP_ERR_INVALID_VERSION, "The file is not the chosen version");
    }

    err = version_expect(app.version);
    if (err == ESP_OK) {
        err = esp_ota_set_boot_partition(job->partition);
    }
    return err == ESP_OK ? ESP_OK : fail(err, "The new firmware was not selected");
}

static esp_err_t update_firmware(void)
{
    job_t job = {0};
    esp_err_t err = begin_firmware(&job);
    if (err != ESP_OK) {
        return fail(err, "The partition is not available");
    }
    err = download(current.file, on_start, write_firmware, &job);
    if (err != ESP_OK) {
        esp_ota_abort(job.ota);
        return fail(err, "The download failed");
    }
    return finish_firmware(&job);
}

/* ------------------------------ Delta OTA ------------------------------ */

/* The patch is applied over the firmware that is running... */
static esp_err_t read_old_firmware(uint8_t *data, size_t size, int offset)
{
    return esp_partition_read(esp_ota_get_running_partition(), offset, data, size);
}

/* ...and the result is written to the other partition */
static esp_err_t write_new_firmware(const uint8_t *data, size_t size, void *arg)
{
    job_t *job = arg;
    return esp_ota_write(job->ota, data, size);
}

static bool header_is_valid(const uint8_t *header)
{
    uint32_t magic;
    uint8_t running[SHA256_SIZE];

    memcpy(&magic, header, sizeof(magic));
    return magic == PATCH_MAGIC
           && esp_partition_get_sha256(esp_ota_get_running_partition(), running) == ESP_OK
           && memcmp(header + sizeof(magic), running, SHA256_SIZE) == 0;
}

static esp_err_t feed_patch(const uint8_t *data, size_t size, void *arg)
{
    job_t *job = arg;
    received_size += size;

    /* First, the header. It can arrive in more than one part */
    if (job->header_size < PATCH_HEADER_SIZE) {
        size_t missing = PATCH_HEADER_SIZE - job->header_size;
        size_t count = size < missing ? size : missing;
        memcpy(job->header + job->header_size, data, count);
        job->header_size += count;
        data += count;
        size -= count;
        if (job->header_size == PATCH_HEADER_SIZE && !header_is_valid(job->header)) {
            return ESP_ERR_INVALID_VERSION;
        }
    }
    return size > 0 ? esp_delta_ota_feed_patch(job->delta, data, size) : ESP_OK;
}

static esp_err_t update_delta(void)
{
    job_t job = {0};
    esp_err_t err = begin_firmware(&job);
    if (err != ESP_OK) {
        return fail(err, "The partition is not available");
    }

    esp_delta_ota_cfg_t config = {
        .user_data = &job,
        .read_cb = read_old_firmware,
        .write_cb_with_user_data = write_new_firmware,
    };
    job.delta = esp_delta_ota_init(&config);
    if (job.delta == NULL) {
        esp_ota_abort(job.ota);
        return fail(ESP_ERR_NO_MEM, "Not enough memory");
    }

    const char *reason = "The download failed";
    err = download(current.file, on_start, feed_patch, &job);
    if (err == ESP_ERR_INVALID_VERSION) {
        reason = "This delta was not created from the running firmware. Use the full firmware";
    } else if (err == ESP_OK) {
        err = esp_delta_ota_finalize(job.delta);
        reason = "The patch was not applied";
    }
    esp_delta_ota_deinit(job.delta);
    if (err != ESP_OK) {
        esp_ota_abort(job.ota);
        return fail(err, reason);
    }
    return finish_firmware(&job);
}

/* --------------------------- SPIFFS partition --------------------------- */

static esp_err_t check_files_size(int64_t size, void *arg)
{
    job_t *job = arg;
    total_size = size;
    /* The image has the size of the partition. Checked before anything is erased */
    return size == job->partition->size ? ESP_OK : ESP_ERR_INVALID_SIZE;
}

static esp_err_t write_files(const uint8_t *data, size_t size, void *arg)
{
    job_t *job = arg;
    if (job->offset + size > job->partition->size) {
        return ESP_ERR_INVALID_SIZE;
    }

    /* The flash is erased in sectors: erase each one when the data reaches it */
    size_t erased = (job->offset + SECTOR_SIZE - 1) / SECTOR_SIZE * SECTOR_SIZE;
    size_t needed = (job->offset + size + SECTOR_SIZE - 1) / SECTOR_SIZE * SECTOR_SIZE;
    if (needed > erased) {
        esp_err_t err = esp_partition_erase_range(job->partition, erased, needed - erased);
        if (err != ESP_OK) {
            return err;
        }
    }

    esp_err_t err = esp_partition_write(job->partition, job->offset, data, size);
    job->offset += size;
    received_size += size;
    return err;
}

static bool files_hash_is_valid(const esp_partition_t *partition)
{
    uint8_t hash[SHA256_SIZE];
    char text[SHA256_SIZE * 2 + 1];

    if (esp_partition_get_sha256(partition, hash) != ESP_OK) {
        return false;
    }
    for (int i = 0; i < SHA256_SIZE; i++) {
        snprintf(text + i * 2, 3, "%02x", hash[i]);
    }
    return strcmp(text, current.sha256) == 0;
}

/* The firmware does not change and the board does not restart */
static esp_err_t update_files(void)
{
    job_t job = {
        .partition = files_partition(),
    };
    if (job.partition == NULL) {
        return fail(ESP_ERR_NOT_FOUND, "SPIFFS partition not found");
    }

    files_unmount();                        // Nobody can use the files during the update
    esp_err_t err = download(current.file, check_files_size, write_files, &job);
    if (err == ESP_OK && !files_hash_is_valid(job.partition)) {
        err = ESP_ERR_INVALID_CRC;
    }

    esp_err_t mount_err = files_mount();
    if (err != ESP_OK) {
        return fail(err, job.offset == 0 ? "The download failed. The files did not change"
                                         : "The files are damaged. Repeat the update of the files");
    }
    return mount_err == ESP_OK ? ESP_OK : fail(mount_err, "The new files were not mounted");
}

/* ------------------------------------------------------------------------ */

static void update_task(void *arg)
{
    ESP_LOGI(TAG, "Installing %s %s", catalog_type_name(current.type), current.version);

    esp_err_t err;
    switch (current.type) {
    case UPDATE_FIRMWARE:
        err = update_firmware();
        break;
    case UPDATE_DELTA:
        err = update_delta();
        break;
    default:
        err = update_files();
        break;
    }

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "%s (%s)", message, esp_err_to_name(err));
        state = UPDATER_FAILED;
    } else if (current.type == UPDATE_FILES) {
        message = "Files updated";
        ESP_LOGI(TAG, "%s", message);
        state = UPDATER_DONE;
    } else {
        message = "Firmware installed. Restarting...";
        ESP_LOGI(TAG, "%s", message);
        state = UPDATER_DONE;
        vTaskDelay(pdMS_TO_TICKS(3000));    // Time for the page to show the result
        esp_restart();
    }
    vTaskDelete(NULL);
}

esp_err_t updater_start(const update_t *update)
{
    /* Called only by the web server task, so two calls never happen at the same time */
    if (state == UPDATER_RUNNING || (state == UPDATER_DONE && current.type != UPDATE_FILES)) {
        return ESP_ERR_INVALID_STATE;
    }
    current = *update;
    total_size = -1;
    received_size = 0;
    message = "Downloading";
    state = UPDATER_RUNNING;
    if (xTaskCreate(update_task, "update", 8192, NULL, 5, NULL) != pdPASS) {
        message = "Not enough memory";
        state = UPDATER_FAILED;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

updater_state_t updater_state(void)
{
    return state;
}

const char *updater_message(void)
{
    return message;
}

int updater_progress(void)
{
    return total_size > 0 ? (int)(received_size * 100 / total_size) : 0;
}
