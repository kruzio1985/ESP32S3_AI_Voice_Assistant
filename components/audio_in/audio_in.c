#include "audio_in.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"
#include "driver/i2s.h"
#include <stdlib.h>

#define TAG "AUDIO_IN"

/* ===== AUDIO FORMAT ===== */
#define SAMPLE_RATE 16000

/* ===== I2S PINS (INMP441) ===== */
#define I2S_BCK_IO  5   // Physical: SCK
#define I2S_WS_IO   4   // Physical: WS (LRCLK)
#define I2S_DI_IO   6   // Physical: SD

/* Legacy I2S uses port number directly */
static const i2s_port_t MIC_PORT = I2S_NUM_1;

static inline int16_t pcm32_to_16(int32_t v)
{
    return (int16_t)(v >> 16);  // keep MSBs from 24-bit data in 32-bit slot
}

void audio_in_init(void)
{
    ESP_LOGI(TAG, "Init I2S RX (legacy API, INMP441)");

    i2s_config_t i2s_cfg = {
        .mode = I2S_MODE_MASTER | I2S_MODE_RX,
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_I2S | I2S_COMM_FORMAT_I2S_MSB,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 6,
        .dma_buf_len = 256,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };

    i2s_pin_config_t pin = {
        .bck_io_num = I2S_BCK_IO,
        .ws_io_num = I2S_WS_IO,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = I2S_DI_IO,
#if SOC_I2S_SUPPORTS_MCLK_GPIO
        .mck_io_num = I2S_PIN_NO_CHANGE,
#endif
    };

    ESP_ERROR_CHECK(i2s_driver_install(MIC_PORT, &i2s_cfg, 0, NULL));
    ESP_ERROR_CHECK(i2s_set_pin(MIC_PORT, &pin));
    ESP_ERROR_CHECK(i2s_set_clk(MIC_PORT, SAMPLE_RATE, I2S_BITS_PER_SAMPLE_32BIT, I2S_CHANNEL_MONO));
    ESP_ERROR_CHECK(i2s_zero_dma_buffer(MIC_PORT));

    ESP_LOGI(TAG, "I2S RX ready (16kHz mono, legacy)");
}

esp_err_t audio_in_read(
    int16_t *out,
    size_t samples,
    size_t *bytes_read,
    TickType_t timeout
)
{
    if (!out || samples == 0) return ESP_ERR_INVALID_ARG;

    size_t bytes32 = samples * sizeof(int32_t);
    int32_t *tmp = malloc(bytes32);
    if (!tmp) return ESP_ERR_NO_MEM;

    size_t br = 0;
    esp_err_t err = i2s_read(MIC_PORT, tmp, bytes32, &br, timeout);
    if (err != ESP_OK || br == 0) {
        free(tmp);
        if (bytes_read) *bytes_read = 0;
        return err != ESP_OK ? err : ESP_OK;
    }

    size_t got = br / sizeof(int32_t);
    for (size_t i = 0; i < got; i++) {
        out[i] = pcm32_to_16(tmp[i]);
    }

    free(tmp);
    if (bytes_read) *bytes_read = got * sizeof(int16_t);
    return ESP_OK;
}
