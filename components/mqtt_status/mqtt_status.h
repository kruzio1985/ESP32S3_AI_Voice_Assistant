#pragma once
#include <stdbool.h>
#include <stdint.h>

/* ===== STAN LOGICZNY ESP ===== */

typedef enum {
    ESP_STATE_BOOT = 0,
    ESP_STATE_IDLE,
    ESP_STATE_LISTENING,
    ESP_STATE_SPEAKING,
    ESP_STATE_ERROR
} esp_state_t;

/* ===== API ===== */

void mqtt_status_init(void);

/* Stan ogólny urządzenia */
void mqtt_status_set_state(esp_state_t s);

/* WiFi */
void mqtt_status_set_wifi(bool ok, int rssi, const char *ssid);

/* Mikrofon (do animacji / poziomu) */
void mqtt_status_set_mic(bool active, int level);

/* Flush buffered RMS when MQTT connects */
void mqtt_status_flush_rms(void);

/* Online status */
void mqtt_status_set_online(bool online);

/* Server connectivity */
void mqtt_status_set_server(bool ok, const char *addr);

/* Simple server status (0/1) */
void mqtt_status_set_server_simple(bool ok);

/* Microphone OK */
void mqtt_status_set_microphone_ok(bool ok);

/* Audio Output OK */
void mqtt_status_set_audio_out_ok(bool ok);

/* Talking status */
void mqtt_status_set_talking(bool talking);

/* ===== LED STATUS (dla drugiego ESP / HA) ===== */
/*
 * r,g,b        : 0–255
 * brightness   : 0–255
 * mode         : dowolny enum po Twojej stronie (IDLE / LISTEN / SPEAK / ERROR)
 * blink        : true = mruga
 */
void mqtt_status_set_led(uint8_t r, uint8_t g, uint8_t b,
                         uint8_t brightness,
                         uint8_t mode,
                         bool blink);
