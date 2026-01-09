#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

void audio_out_init(void);

/* Write raw PCM (16kHz, mono, 16-bit) to speaker */
esp_err_t audio_out_write_pcm(const int16_t *data, size_t samples);

/* Simple confirmation beeps */
void audio_out_beep_startup(void);
void audio_out_beep_click(void);

/* Optional helpers */
void audio_out_set_volume(int percent);
int  audio_out_get_volume(void);

#ifdef __cplusplus
}
#endif
