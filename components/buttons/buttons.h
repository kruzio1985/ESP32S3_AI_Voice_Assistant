#pragma once

typedef void (*button_cb_t)(void);

/* init */
void buttons_init(void);

/* RECORD (GPIO 40) */
void buttons_set_record_cb(button_cb_t cb);

/* STATUS (GPIO 0) – HOLD semantics */
void buttons_set_led_press_cb(button_cb_t cb);
void buttons_set_led_release_cb(button_cb_t cb);
