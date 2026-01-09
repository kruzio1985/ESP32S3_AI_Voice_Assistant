#include "audio_out.h"
#include "esp_log.h"
#include "math.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2s.h"

#define TAG "AUDIO_OUT"

/* ===== AUDIO FORMAT ===== */
#define SAMPLE_RATE     16000
#define BEEP_FREQ_HZ    1200
#define BEEP_MS         120
#define BEEP_AMPLITUDE  1800

/* ===== I2S PINS (MAX98357A) ===== */
#define I2S_BCK_IO  15
#define I2S_WS_IO   16
#define I2S_DO_IO   7

static const i2s_port_t SPK_PORT = I2S_NUM_0;
static int s_volume = 100;

void audio_out_init(void)
{
    ESP_LOGI(TAG, "Init I2S TX (MAX98357A, legacy)");

    i2s_config_t i2s_cfg = {
        .mode = I2S_MODE_MASTER | I2S_MODE_TX,
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_I2S | I2S_COMM_FORMAT_I2S_MSB,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 8,
        .dma_buf_len = 512,
        .use_apll = false,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0
    };

    i2s_pin_config_t pin = {
        .bck_io_num = I2S_BCK_IO,
        .ws_io_num = I2S_WS_IO,
        .data_out_num = I2S_DO_IO,
        .data_in_num = I2S_PIN_NO_CHANGE,
#if SOC_I2S_SUPPORTS_MCLK_GPIO
        .mck_io_num = I2S_PIN_NO_CHANGE,
#endif
    };

    ESP_ERROR_CHECK(i2s_driver_install(SPK_PORT, &i2s_cfg, 0, NULL));
    ESP_ERROR_CHECK(i2s_set_pin(SPK_PORT, &pin));
    ESP_ERROR_CHECK(i2s_set_clk(SPK_PORT, SAMPLE_RATE, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_MONO));
    ESP_ERROR_CHECK(i2s_zero_dma_buffer(SPK_PORT));

    ESP_LOGI(TAG, "I2S TX ready (16kHz mono, legacy)");
}

esp_err_t audio_out_write_pcm(const int16_t *data, size_t samples)
{
    if (!data || samples == 0) return ESP_ERR_INVALID_ARG;

    size_t written = 0;
    return i2s_write(SPK_PORT, (const void *)data, samples * sizeof(int16_t), &written, portMAX_DELAY);
}

/* ===== BEEPS ===== */

static void play_beep(int freq, int duration_ms)
{
    int samples = (SAMPLE_RATE * duration_ms) / 1000;
    int16_t *buf = malloc(samples * sizeof(int16_t));
    if (!buf) return;

    double amp = (BEEP_AMPLITUDE * s_volume) / 100.0;

    for (int i = 0; i < samples; i++) {
        double phase = 2.0 * M_PI * freq * i / SAMPLE_RATE;
        buf[i] = (int16_t)(sin(phase) * amp);
    }

    audio_out_write_pcm(buf, samples);
    free(buf);
}

void audio_out_beep_startup(void)
{
    play_beep(900, 200);
}

void audio_out_beep_click(void)
{
    play_beep(BEEP_FREQ_HZ, BEEP_MS);
}

void audio_out_set_volume(int percent)
{
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    s_volume = percent;
}

int audio_out_get_volume(void)
{
    return s_volume;
}
