#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "driver/gpio.h"

#include "audio_out.h"
#include "audio_in.h"
#include "buttons.h"
#include "http_audio.h"
#include "board_led.h"

/* ===== MQTT / HA ===== */
#include "mqtt_app.h"
#include "mqtt_status.h"
#include "ha_discovery.h"

#define TAG "MAIN"

/* MQTT */
#define MQTT_BROKER_IP    ""
#define MQTT_BROKER_PORT  1883
#define MQTT_USERNAME     ""
#define MQTT_PASSWORD     ""

/* WIFI */
#define WIFI_SSID     ""
#define WIFI_PASSWORD ""

/* ===== GLOBAL STATE ===== */
static bool g_server_ok = false;
static led_state_t g_last_led_state = LED_IDLE;

/* STATUS button hold */
static volatile bool g_status_held = false;

/* WiFi ready gate */
static volatile bool g_wifi_ready = false;

/* ================= WIFI ================= */

static void wifi_event_handler(void* arg, esp_event_base_t base, int32_t id, void* data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    }
    else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ESP_LOGI(TAG, "WiFi connected (GOT IP)");
        g_wifi_ready = true;

        g_last_led_state = LED_IDLE;
        if (!g_status_held) {
            board_led_force_reset(LED_IDLE);  // Force reset from ERROR state
        }

        mqtt_status_set_wifi(true, -50, WIFI_SSID);
        mqtt_status_set_state(ESP_STATE_IDLE);
    }
    else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(TAG, "WiFi disconnected");
        g_wifi_ready = false;

        g_last_led_state = LED_ERROR;
        if (!g_status_held) {
            board_led_set_state(LED_ERROR);
        }

        mqtt_status_set_wifi(false, -100, "");
        mqtt_status_set_state(ESP_STATE_ERROR);
    }
}

static void wifi_init(void)
{
    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_handler, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event_handler, NULL);

    wifi_config_t wifi = {0};
    strcpy((char*)wifi.sta.ssid, WIFI_SSID);
    strcpy((char*)wifi.sta.password, WIFI_PASSWORD);

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi);
    esp_wifi_start();
}

/* ================= AUDIO ================= */

#define CHUNK_MS        20
#define CHUNK_SAMPLES   320
#define CHUNK_BYTES     (CHUNK_SAMPLES * sizeof(int16_t))

/* VAD / phrase capture */
#define RMS_NOISE_FLOOR   25   /* Everything below = silence */
#define RMS_START         250  /* Start of speech (TV usually <100) */
#define RMS_END           80   /* End of speech (hysteresis) */
#define RMS_STOP_HOLD_MS  2000  /* Hold time for longer sentences with pauses */
#define MIN_UTT_MS       250
#define MAX_UTT_MS       10000

#define MIN_UTT_BYTES    ((MIN_UTT_MS * 16 * 2))
#define MAX_UTT_BYTES    ((MAX_UTT_MS * 16 * 2))

static int compute_rms(const int16_t *buf, int samples)
{
    int64_t sum = 0;
    for (int i = 0; i < samples; i++) {
        int32_t s = buf[i];
        sum += (int64_t)s * (int64_t)s;
    }
    return (int)sqrt((double)sum / (double)samples);
}

/* ================= SELF TEST ================= */
/* Jednorazowy test po starcie:
 * - głośnik: beep
 * - mikrofon: RMS > 100
 */
static void audio_self_test(void)
{
    bool mic_ok = false;

    

    /* 🎙️ TEST MIKROFONU */
    int16_t buf[320];

    for (int i = 0; i < 10; i++) {
        size_t br = 0;
        if (audio_in_read(buf, (sizeof(buf) / sizeof(int16_t)), &br, pdMS_TO_TICKS(100)) == ESP_OK && br > 0) {
            int rms = compute_rms(buf, (int)(br / sizeof(int16_t)));
            ESP_LOGI(TAG, "SELFTEST MIC RMS=%d (attempt %d)", rms, i + 1);
            if (rms > 100) {
                mic_ok = true;
                break;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }

    mqtt_app_publish(
        "esp/ai_speaker/selftest",
        mic_ok ? "{\"mic\":1,\"speaker\":1}" : "{\"mic\":0,\"speaker\":1}",
        true
    );
}

/* ===== RECORD BUTTON ===== */
static volatile bool g_force_capture = false;

static void on_button_record(void)
{
    ESP_LOGI(TAG, "🎙️ RECORD: debug force capture/send");
    g_force_capture = true;
    audio_out_beep_click();
}

/* ===== STATUS BUTTON ===== */
static void on_button_status_press(void)
{
    g_status_held = true;

    bool ai_ok  = http_audio_server_ok();
    bool tts_ok = http_audio_piper_ok();

    if (ai_ok && tts_ok) {
        board_led_force_reset(LED_OK);
    } else if (ai_ok || tts_ok) {
        board_led_set_rgb(255, 150, 0, 200);
    } else {
        board_led_force_reset(LED_ERROR);
    }
}

static void on_button_status_release(void)
{
    g_status_held = false;
    board_led_force_reset(g_last_led_state);
}

/* ===== AUDIO TASK ===== */
static void audio_stream_task(void *arg)
{
    int16_t *chunk = heap_caps_malloc(CHUNK_BYTES, MALLOC_CAP_INTERNAL);

    uint8_t *utt = heap_caps_malloc(MAX_UTT_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!utt) {
        utt = heap_caps_malloc(MAX_UTT_BYTES, MALLOC_CAP_8BIT);
    }

    if (!chunk || !utt) {
        ESP_LOGE(TAG, "Audio alloc failed (chunk=%p utt=%p)", chunk, utt);
        vTaskDelete(NULL);
        return;
    }

    bool capturing = false;
    static volatile bool g_playing = false; /* gate mic while TTS is playing */
    int hold_ms = 0;
    size_t utt_len = 0;

    led_state_t led_now = LED_BOOT;

    while (1) {

        if (!g_wifi_ready) {

            if (!g_status_held && led_now != LED_ERROR) {
                led_now = LED_ERROR;
                g_last_led_state = LED_ERROR;
                board_led_set_state(LED_ERROR);
            }
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        size_t bytes_read = 0;
        if (audio_in_read(chunk, CHUNK_SAMPLES, &bytes_read, portMAX_DELAY) != ESP_OK)
            continue;
        if (bytes_read == 0)
            continue;

        int rms = compute_rms(chunk, (int)(bytes_read / sizeof(int16_t)));
        
        /* Only log RMS when >= 150 to reduce spam */
        if (rms >= 150) {
            ESP_LOGI("MIC", "RMS=%d", rms);
        }
        
        /* Publish RMS even if MQTT not connected yet - store buffering todo */
        mqtt_status_set_mic(true, rms);

        /* If speaker is playing, do not capture (prevents feedback loop) */
        if (g_playing) {
            mqtt_status_set_mic(false, 0);
            if (!g_status_held && led_now != LED_SPEAKER_ACTIVE) {
                led_now = LED_SPEAKER_ACTIVE;
                g_last_led_state = LED_SPEAKER_ACTIVE;
                board_led_set_state(LED_SPEAKER_ACTIVE);
            }
            mqtt_status_set_state(ESP_STATE_SPEAKING);
            capturing = false;
            g_force_capture = false;
            utt_len = 0;
            hold_ms = 0;
            vTaskDelay(pdMS_TO_TICKS(CHUNK_MS));
            continue;
        }

        if (!capturing) {
            /* Set IDLE when not capturing and WiFi ready */
            if (!g_status_held && led_now != LED_IDLE) {
                ESP_LOGI(TAG, "LED: BOOT→IDLE");
                led_now = LED_IDLE;
                g_last_led_state = LED_IDLE;
                board_led_set_state(LED_IDLE);
            }

            if (g_force_capture || rms >= RMS_START) {
                capturing = true;
                hold_ms = RMS_STOP_HOLD_MS;
                utt_len = 0;

                if (!g_status_held && led_now != LED_MIC_ACTIVE) {
                    led_now = LED_MIC_ACTIVE;
                    g_last_led_state = LED_MIC_ACTIVE;
                    board_led_set_state(LED_MIC_ACTIVE);
                }

                mqtt_status_set_state(ESP_STATE_LISTENING);
                mqtt_status_set_talking(true);  /* Send Talking=1 when capturing starts */
            } else {
                mqtt_status_set_state(ESP_STATE_IDLE);
                if (!g_status_held && led_now != LED_IDLE) {
                    led_now = LED_IDLE;
                    g_last_led_state = LED_IDLE;
                    board_led_set_state(LED_IDLE);
                }
                continue;
            }
        }

        /* Use hysteresis: start at RMS_START, end at RMS_END */
        if (rms >= RMS_END) {
            hold_ms = RMS_STOP_HOLD_MS;
        } else {
            if (hold_ms > 0) hold_ms -= CHUNK_MS;
        }

        if (utt_len + bytes_read <= MAX_UTT_BYTES) {
            memcpy(utt + utt_len, chunk, bytes_read);
            utt_len += bytes_read;
        } else {
            hold_ms = 0;
        }

        if (hold_ms <= 0) {
            capturing = false;
            g_force_capture = false;

            if (utt_len < MIN_UTT_BYTES) {
                utt_len = 0;
                mqtt_status_set_state(ESP_STATE_IDLE);

                if (!g_status_held && led_now != LED_IDLE) {
                    led_now = LED_IDLE;
                    g_last_led_state = LED_IDLE;
                    board_led_set_state(LED_IDLE);
                }
                continue;
            }

            if (!g_status_held && led_now != LED_SPEAKER_ACTIVE) {
                led_now = LED_SPEAKER_ACTIVE;
                g_last_led_state = LED_SPEAKER_ACTIVE;
                board_led_set_state(LED_SPEAKER_ACTIVE);
            }

            mqtt_status_set_state(ESP_STATE_SPEAKING);

            g_playing = true;

            esp_err_t err = http_audio_send_chunk_and_play((const int16_t*)utt, utt_len);

            g_playing = false;

            if (err == ESP_OK) {
                g_server_ok = true;

                if (!g_status_held) {
                    led_now = LED_OK;
                    g_last_led_state = LED_OK;
                    board_led_set_state(LED_OK);
                }
            } else {
                g_server_ok = false;
                mqtt_status_set_state(ESP_STATE_ERROR);

                if (!g_status_held) {
                    led_now = LED_ERROR;
                    g_last_led_state = LED_ERROR;
                    board_led_set_state(LED_ERROR);
                }
            }

            vTaskDelay(pdMS_TO_TICKS(250));

            if (!g_status_held) {
                led_now = LED_IDLE;
                g_last_led_state = LED_IDLE;
                board_led_set_state(LED_IDLE);
            }

            mqtt_status_set_talking(false);
            mqtt_status_set_state(ESP_STATE_IDLE);

            utt_len = 0;
        }
    }
}

/* ================= APP MAIN ================= */

void app_main(void)
{
    ESP_LOGI(TAG, "🔥 ESP AI Speaker – OK (1 request per phrase)");

    audio_out_init();
    audio_in_init();
	audio_out_beep_startup();

    /* >>> DODANE: self-test po starcie <<< */
    audio_self_test();

    http_audio_cfg_t http_cfg = {
        .host = "",
        .port = 9000,
        .path = "/api/ask",
        .timeout_ms = 300000
    };
    ESP_ERROR_CHECK(http_audio_init(&http_cfg));

    board_led_init(GPIO_NUM_48);
    board_led_set_state(LED_BOOT);

    buttons_init();
    buttons_set_record_cb(on_button_record);
    buttons_set_led_press_cb(on_button_status_press);
    buttons_set_led_release_cb(on_button_status_release);

    wifi_init();

    mqtt_app_init(
        MQTT_BROKER_IP,
        MQTT_BROKER_PORT,
        "esp_ai_speaker",
        MQTT_USERNAME,
        MQTT_PASSWORD
    );
    mqtt_app_start();

    mqtt_status_init();

    ESP_LOGI(TAG, "Creating audio_stream_task...");
    xTaskCreate(audio_stream_task, "audio_stream", 8192, NULL, 5, NULL);
    ESP_LOGI(TAG, "audio_stream_task created");

    /* Wait for MQTT connection then send discovery */
    bool discovery_sent = false;
    int status_counter = 0;
    
    while (1) {
        if (!discovery_sent && mqtt_app_is_connected()) {
            ESP_LOGI(TAG, "MQTT connected - sending discovery");
            ha_discovery_publish();
            
            /* Send initial status after discovery */
            mqtt_status_set_online(true);
            mqtt_status_set_microphone_ok(true);
            mqtt_status_set_audio_out_ok(true);
            mqtt_status_set_server_simple(true);
            
            discovery_sent = true;
        }
        
        /* Periodic status update every 5 seconds */
        if (status_counter++ >= 5) {
            status_counter = 0;
            mqtt_status_set_online(mqtt_app_is_connected());
            mqtt_status_set_microphone_ok(true);
            mqtt_status_set_audio_out_ok(true);
            
            /* Server status - assume ok (don't test with blocking HTTP in main loop) */
            mqtt_status_set_server_simple(true);
            
            /* Always send Talking = 0 (unless audio_task overrides) */
            mqtt_status_set_talking(false);
        }
        
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

