/******************************************************************************
* Challenge 4 - Smart Doorbell
* Plays a .wav file with the DAC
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
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/dac_continuous.h"
#include "esp_log.h"
#include "esp_spiffs.h"

#include "sound.h"

#define MOUNT_POINT     "/storage"
#define FILE_PATH       MOUNT_POINT "/doorbell.wav"

#define FRAMES          512     // Frames read each time. One frame has one sample of each channel
#define DMA_BUFFERS     4
#define DMA_BUFFER_SIZE 1024

static const char *TAG = "sound";

typedef struct {
    uint32_t rate;
    uint16_t channels;
    uint16_t bits;
    uint32_t data_size;         // Bytes of sound
} wav_t;

typedef struct __attribute__((packed)) {
    uint16_t format;            // 1 = PCM
    uint16_t channels;
    uint32_t rate;
    uint32_t bytes_per_second;
    uint16_t bytes_per_frame;
    uint16_t bits;
} wav_format_t;

/* A .wav file is a list of blocks: 4 letters, size and content. Leaves the file
 * at the first byte of sound. Many programs add other blocks before the sound,
 * so its position is not always the byte 44.
 */
static esp_err_t read_header(FILE *file, wav_t *wav)
{
    char riff[12];
    if (fread(riff, 1, sizeof(riff), file) != sizeof(riff)
            || memcmp(riff, "RIFF", 4) != 0 || memcmp(riff + 8, "WAVE", 4) != 0) {
        return ESP_ERR_NOT_SUPPORTED;
    }

    struct {
        char id[4];
        uint32_t size;
    } block;
    *wav = (wav_t) {0};
    while (fread(&block, 1, sizeof(block), file) == sizeof(block)) {
        if (memcmp(block.id, "data", 4) == 0) {
            wav->data_size = block.size;
            bool supported = wav->rate > 0 && (wav->channels == 1 || wav->channels == 2)
                             && (wav->bits == 8 || wav->bits == 16);
            return supported ? ESP_OK : ESP_ERR_NOT_SUPPORTED;
        }

        uint32_t skip = block.size + (block.size & 1);  // The blocks have an even size
        if (memcmp(block.id, "fmt ", 4) == 0) {
            wav_format_t format;
            if (block.size < sizeof(format) || fread(&format, 1, sizeof(format), file) != sizeof(format)
                    || format.format != 1) {
                return ESP_ERR_NOT_SUPPORTED;
            }
            wav->rate = format.rate;
            wav->channels = format.channels;
            wav->bits = format.bits;
            skip -= sizeof(format);
        }
        if (fseek(file, skip, SEEK_CUR) != 0) {
            break;
        }
    }
    return ESP_ERR_NOT_SUPPORTED;
}

/* The DAC has 8 bits, from 0 to 255. The .wav of 16 bits goes from -32768 to 32767 */
static void convert(const wav_t *wav, const uint8_t *raw, uint8_t *out, size_t frames)
{
    size_t frame_size = wav->channels * wav->bits / 8;
    for (size_t i = 0; i < frames; i++) {
        const uint8_t *sample = raw + i * frame_size;
        out[i] = wav->bits == 8 ? sample[0] : (uint8_t)(sample[1] + 128);   // Only the high byte
    }
}

static esp_err_t play_file(FILE *file)
{
    static uint8_t raw[FRAMES * 4];     // Up to 2 channels of 16 bits
    static uint8_t out[FRAMES];

    wav_t wav;
    esp_err_t err = read_header(file, &wav);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Use a PCM .wav of 8 or 16 bits");
        return err;
    }
    ESP_LOGI(TAG, "%" PRIu32 " Hz, %u bits, %u channel(s)", wav.rate, wav.bits, wav.channels);

    /* DAC channel 1: GPIO18 on the ESP32-S2 and GPIO26 on the ESP32 */
    dac_continuous_handle_t dac;
    dac_continuous_config_t config = {
        .chan_mask = DAC_CHANNEL_MASK_CH1,
        .desc_num = DMA_BUFFERS,
        .buf_size = DMA_BUFFER_SIZE,
        .freq_hz = wav.rate,
        .clk_src = DAC_DIGI_CLK_SRC_DEFAULT,
        .chan_mode = DAC_CHANNEL_MODE_SIMUL,
    };
    err = dac_continuous_new_channels(&config, &dac);
    if (err != ESP_OK) {
        return err;
    }
    err = dac_continuous_enable(dac);

    size_t frame_size = wav.channels * wav.bits / 8;
    size_t remaining = wav.data_size / frame_size;
    while (err == ESP_OK && remaining > 0) {
        size_t frames = fread(raw, frame_size, remaining < FRAMES ? remaining : FRAMES, file);
        if (frames == 0) {
            break;                      // The file is shorter than the header says
        }
        convert(&wav, raw, out, frames);
        err = dac_continuous_write(dac, out, frames, NULL, 1000);
        remaining -= frames;
    }

    /* The write returns when the data is in the DMA buffers: wait for them to be played */
    vTaskDelay(pdMS_TO_TICKS(DMA_BUFFERS * DMA_BUFFER_SIZE * 1000 / wav.rate + 20));
    dac_continuous_disable(dac);
    dac_continuous_del_channels(dac);
    return err;
}

esp_err_t sound_play(void)
{
    esp_vfs_spiffs_conf_t config = {
        .base_path = MOUNT_POINT,
        .partition_label = "storage",
        .max_files = 2,
    };
    esp_err_t err = esp_vfs_spiffs_register(&config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "SPIFFS not mounted: %s", esp_err_to_name(err));
        return err;
    }

    FILE *file = fopen(FILE_PATH, "rb");
    if (file == NULL) {
        ESP_LOGE(TAG, "%s not found", FILE_PATH);
        err = ESP_ERR_NOT_FOUND;
    } else {
        err = play_file(file);
        fclose(file);
    }
    esp_vfs_spiffs_unregister("storage");
    return err;
}
