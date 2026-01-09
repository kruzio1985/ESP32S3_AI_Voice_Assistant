#pragma once

#include "esp_err.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    const char *host;
    int port;
    const char *path;       // np. "/api/ask"
    int timeout_ms;         // np. 12000
} http_audio_cfg_t;

/**
 * Initialize module (store config).
 */
esp_err_t http_audio_init(const http_audio_cfg_t *cfg);

/**
 * Check if main dialog server is reachable (port 9000).
 */
bool http_audio_server_ok(void);

/**
 * Check if Piper TTS server is reachable (port 8000).
 */
bool http_audio_piper_ok(void);

/**
 * Send a PCM chunk to server.
 * - body: raw PCM 16kHz mono 16-bit
 * - response: RAW PCM or WAV (16kHz / mono / 16-bit)
 * - audio is played immediately via audio_out (I2S)
 *
 * Returns ESP_OK if request completed (even if response body empty).
 */
esp_err_t http_audio_send_chunk_and_play(const int16_t *pcm, size_t bytes);
