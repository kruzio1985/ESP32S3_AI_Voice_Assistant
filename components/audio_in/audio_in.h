#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

void audio_in_init(void);

/* Read mono 16-bit PCM (16kHz) */
esp_err_t audio_in_read(
    int16_t *out,
    size_t samples,
    size_t *bytes_read,
    TickType_t timeout
);

#ifdef __cplusplus
}
#endif
