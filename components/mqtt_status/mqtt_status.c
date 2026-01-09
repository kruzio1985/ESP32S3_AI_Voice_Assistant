#include "mqtt_status.h"
#include "mqtt_app.h"
#include <stdio.h>

#define BASE "esp/ai_speaker"

/* ================= INIT ================= */

void mqtt_status_init(void)
{
    mqtt_status_set_state(ESP_STATE_BOOT);
}

/* ================= STATE ================= */

void mqtt_status_set_state(esp_state_t s)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", s);
    mqtt_app_publish(BASE "/state", buf, true);
}

/* ================= WIFI ================= */

void mqtt_status_set_wifi(bool ok, int rssi, const char *ssid)
{
    char buf[64];
    snprintf(buf, sizeof(buf),
        "{\"ok\":%d,\"rssi\":%d,\"ssid\":\"%s\"}",
        ok, rssi, ssid ? ssid : "");
    mqtt_app_publish(BASE "/wifi", buf, true);
}

/* ================= MIC ================= */

static int last_rms = 0;  /* Buffer latest RMS to publish on MQTT connect */

void mqtt_status_set_mic(bool active, int level)
{
    last_rms = level;  /* Always cache latest RMS */
    
    /* Microphone active status: 1/0 */
    mqtt_app_publish(BASE "/mic", active ? "1" : "0", false);
    
    /* RMS level as integer */
    char rms_buf[16];
    snprintf(rms_buf, sizeof(rms_buf), "%d", level);
    mqtt_app_publish(BASE "/rms", rms_buf, false);
}

void mqtt_status_flush_rms(void)
{
    /* Called on MQTT connect to publish last known RMS */
    if (last_rms > 0) {
        char rms_buf[16];
        snprintf(rms_buf, sizeof(rms_buf), "%d", last_rms);
        mqtt_app_publish(BASE "/rms", rms_buf, false);
    }
}

/* ================= ONLINE ================= */

void mqtt_status_set_online(bool online)
{
    mqtt_app_publish(BASE "/online", online ? "1" : "0", true);
}

/* ================= SERVER ================= */

void mqtt_status_set_server(bool ok, const char *addr)
{
    char buf[96];
    snprintf(buf, sizeof(buf),
        "{\"ok\":%d,\"addr\":\"%s\"}",
        ok, addr ? addr : "");
    mqtt_app_publish(BASE "/server", buf, true);
}

/* Simple server status for HA binary sensor (0/1) */
void mqtt_status_set_server_simple(bool ok)
{
    mqtt_app_publish(BASE "/server", ok ? "1" : "0", true);
}

/* ================= SELFTEST (mic_ok + speaker_ok in one JSON) ================= */

static int g_selftest_mic = 1;
static int g_selftest_speaker = 1;

void mqtt_status_set_microphone_ok(bool ok)
{
    g_selftest_mic = ok ? 1 : 0;
    char buf[32];
    snprintf(buf, sizeof(buf), "{\"mic\":%d,\"speaker\":%d}", g_selftest_mic, g_selftest_speaker);
    mqtt_app_publish(BASE "/selftest", buf, true);
}

void mqtt_status_set_audio_out_ok(bool ok)
{
    g_selftest_speaker = ok ? 1 : 0;
    char buf[32];
    snprintf(buf, sizeof(buf), "{\"mic\":%d,\"speaker\":%d}", g_selftest_mic, g_selftest_speaker);
    mqtt_app_publish(BASE "/selftest", buf, true);
}

/* ================= TALKING ================= */

void mqtt_status_set_talking(bool talking)
{
    mqtt_app_publish(BASE "/talking", talking ? "1" : "0", true);  /* retain=true for HA to see */
}

/* ================= LED ================= */
/*
 * r,g,b        : 0–255
 * brightness   : 0–255
 * mode         : enum (np. IDLE / LISTEN / SPEAK / ERROR)
 * blink        : 0/1
 *
 * retain = true → drugi ESP po restarcie zna stan
 */

void mqtt_status_set_led(uint8_t r, uint8_t g, uint8_t b,
                         uint8_t brightness,
                         uint8_t mode,
                         bool blink)
{
    char buf[96];
    snprintf(buf, sizeof(buf),
        "{\"r\":%d,\"g\":%d,\"b\":%d,"
        "\"brightness\":%d,"
        "\"mode\":%d,"
        "\"blink\":%d}",
        r, g, b, brightness, mode, blink);

    mqtt_app_publish(BASE "/led", buf, true);
}
