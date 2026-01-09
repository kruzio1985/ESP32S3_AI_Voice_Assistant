#pragma once
#include <stdint.h>

typedef enum {
    LED_BOOT,
    LED_IDLE,

    LED_MIC_IDLE,
    LED_MIC_ACTIVE,

    LED_SPEAKER_ACTIVE,

    LED_OK,
    LED_ERROR
} led_state_t;

void board_led_init(int gpio);
void board_led_set_state(led_state_t state);

/* Force reset from OK/ERROR status (bypasses state machine) */
void board_led_force_reset(led_state_t target_state);

/* direct RGB control */
void board_led_set_rgb(uint8_t r, uint8_t g, uint8_t b, uint8_t brightness);

/* opcjonalnie pod audio */
void board_led_set_mic_level(uint8_t level); // 0–255
