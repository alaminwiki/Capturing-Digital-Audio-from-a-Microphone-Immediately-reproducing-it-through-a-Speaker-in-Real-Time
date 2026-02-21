#include <stdio.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2s.h"
#include "esp_log.h"

#define TAG "LIVE_AUDIO"

#define SAMPLE_RATE   16000
#define BUF_LEN       1024

// MAX98357A
#define SPK_I2S   I2S_NUM_0
#define SPK_BCLK  14
#define SPK_LRC   15
#define SPK_DIN   32

// INMP441
#define MIC_I2S   I2S_NUM_1
#define MIC_BCLK  26
#define MIC_LRC   25
#define MIC_DOUT  33

static int32_t mic_buf[BUF_LEN];
static int16_t spk_buf[BUF_LEN];

void init_speaker_i2s(void)
{
    i2s_config_t cfg = {
        .mode = I2S_MODE_MASTER | I2S_MODE_TX,
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .dma_buf_count = 4,
        .dma_buf_len = BUF_LEN,
        .use_apll = false,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    };
    i2s_pin_config_t pins = {
        .bck_io_num = SPK_BCLK,
        .ws_io_num = SPK_LRC,
        .data_out_num = SPK_DIN,
        .data_in_num = I2S_PIN_NO_CHANGE,
    };
    i2s_driver_install(SPK_I2S, &cfg, 0, NULL);
    i2s_set_pin(SPK_I2S, &pins);
    i2s_zero_dma_buffer(SPK_I2S);
}

void init_mic_i2s(void)
{
    i2s_config_t cfg = {
        .mode = I2S_MODE_MASTER | I2S_MODE_RX,
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .dma_buf_count = 4,
        .dma_buf_len = BUF_LEN,
        .use_apll = false,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    };
    i2s_pin_config_t pins = {
        .bck_io_num = MIC_BCLK,
        .ws_io_num = MIC_LRC,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = MIC_DOUT,
    };
    i2s_driver_install(MIC_I2S, &cfg, 0, NULL);
    i2s_set_pin(MIC_I2S, &pins);
}

void app_main(void)
{
    size_t bytes_read = 0;
    size_t bytes_written = 0;

    ESP_LOGI(TAG, "LIVE MIC → SPEAKER (INMP441 → MAX98357A)");

    init_speaker_i2s();
    init_mic_i2s();

    while (1)
    {
        i2s_read(MIC_I2S, mic_buf, sizeof(mic_buf), &bytes_read, portMAX_DELAY);
        int samples = bytes_read / 4;

        for (int i = 0; i < samples; i++) {
            int32_t tmp = mic_buf[i] >> 8;   // 24-bit
            tmp /= 8;                        // reduce volume to prevent noise
            if (tmp > 32767) tmp = 32767;
            if (tmp < -32768) tmp = -32768;
            spk_buf[i] = (int16_t)tmp;
        }

        i2s_write(SPK_I2S, spk_buf, samples*2, &bytes_written, portMAX_DELAY);
    }
}
