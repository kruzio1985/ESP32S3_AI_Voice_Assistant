#include "http_audio.h"

#include "esp_http_client.h"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>

#include "audio_out.h"

#define TAG "HTTP_AUDIO"
#define RXBUF 4096

static http_audio_cfg_t s_cfg;

/* ===== LE HELPERS ===== */
static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

static uint16_t le16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

/* ===== WAV INFO ===== */
typedef struct {
    int sr, ch, bps;
    int data_off;
} wav_info_t;

static bool wav_parse(const uint8_t *b, int n, wav_info_t *w)
{
    if (n < 44) return false;
    if (memcmp(b, "RIFF", 4) != 0) return false;
    if (memcmp(b + 8, "WAVE", 4) != 0) return false;

    int pos = 12;
    bool got_fmt = false, got_data = false;

    while (pos + 8 <= n) {
        const uint8_t *id = b + pos;
        uint32_t sz = le32(b + pos + 4);
        pos += 8;
        if (pos + (int)sz > n) break;

        if (memcmp(id, "fmt ", 4) == 0) {
            w->ch  = le16(b + pos + 2);
            w->sr  = le32(b + pos + 4);
            w->bps = le16(b + pos + 14);
            got_fmt = true;
        } else if (memcmp(id, "data", 4) == 0) {
            w->data_off = pos;
            got_data = true;
            break;
        }

        pos += sz;
        if (pos & 1) pos++;
    }

    return got_fmt && got_data;
}

/* ===== INIT ===== */
esp_err_t http_audio_init(const http_audio_cfg_t *cfg)
{
    if (!cfg || !cfg->host || !cfg->path) return ESP_ERR_INVALID_ARG;
    s_cfg = *cfg;

    ESP_LOGI(TAG, "HTTP audio init: http://%s:%d%s",
             s_cfg.host, s_cfg.port, s_cfg.path);
    return ESP_OK;
}

/* ===== SERVER STATUS ===== */
bool http_audio_server_ok(void)
{
    if (!s_cfg.host) return false;

    char url[128];
    snprintf(url, sizeof(url), "http://%s:9000/", s_cfg.host);

    esp_http_client_config_t cfg = {
        .url = url,
        .method = HTTP_METHOD_GET,
        .timeout_ms = 1500,
    };

    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (!c) return false;

    esp_err_t err = esp_http_client_perform(c);
    int status = esp_http_client_get_status_code(c);

    esp_http_client_cleanup(c);
    return (err == ESP_OK && status > 0 && status < 500);
}

/* ===== PIPER STATUS ===== */
bool http_audio_piper_ok(void)
{
    if (!s_cfg.host) return false;

    char url[128];
    snprintf(url, sizeof(url), "http://%s:8000/", s_cfg.host);

    esp_http_client_config_t cfg = {
        .url = url,
        .method = HTTP_METHOD_GET,
        .timeout_ms = 1500,
    };

    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (!c) return false;

    esp_err_t err = esp_http_client_perform(c);
    int status = esp_http_client_get_status_code(c);

    esp_http_client_cleanup(c);
    return (err == ESP_OK && status > 0 && status < 500);
}

/* ===== SEND + PLAY ===== */
esp_err_t http_audio_send_chunk_and_play(const int16_t *pcm, size_t bytes)
{
    if (!pcm || bytes == 0) return ESP_ERR_INVALID_ARG;

    char url[256];
    snprintf(url, sizeof(url), "http://%s:%d%s",
             s_cfg.host, s_cfg.port, s_cfg.path);

    ESP_LOGI(TAG, "POST %s (%d bytes)", url, (int)bytes);

    esp_http_client_config_t cfg = {
        .url = url,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 300000,
        .buffer_size = RXBUF,
        .buffer_size_tx = RXBUF,
    };

    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (!c) return ESP_FAIL;

    esp_http_client_set_header(c, "Content-Type", "application/octet-stream");
    esp_http_client_set_header(c, "Accept", "application/octet-stream, audio/wav");
    esp_http_client_set_header(c, "Connection", "close");
    esp_http_client_set_header(c, "X-Audio-Format", "pcm_s16le_16k_mono");

    if (esp_http_client_open(c, bytes) != ESP_OK) {
        ESP_LOGE(TAG, "http open failed");
        goto fail;
    }

    esp_http_client_write(c, (const char *)pcm, bytes);
    esp_http_client_fetch_headers(c);

    uint8_t *buf = malloc(RXBUF);
    if (!buf) goto fail;

    int got = esp_http_client_read(c, (char *)buf, RXBUF);
    if (got <= 0) {
        ESP_LOGW(TAG, "No audio received");
        free(buf);
        goto done;
    }

    wav_info_t w;
    if (wav_parse(buf, got, &w)) {
        audio_out_write_pcm(
            (const int16_t *)(buf + w.data_off),
            (got - w.data_off) / 2
        );
    } else {
        audio_out_write_pcm((const int16_t *)buf, got / 2);
    }

    while ((got = esp_http_client_read(c, (char *)buf, RXBUF)) > 0) {
        audio_out_write_pcm((const int16_t *)buf, got / 2);
    }

    free(buf);

done:
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
    return ESP_OK;

fail:
    esp_http_client_cleanup(c);
    return ESP_FAIL;
}
