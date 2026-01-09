#include "ha_discovery.h"
#include "mqtt_app.h"

/*
 * Home Assistant MQTT Discovery
 * Wszystkie encje READ-ONLY
 * Urządzenie: AI Speaker (ESP32)
 */

#define DEVICE_JSON \
"\"device\":{" \
"\"identifiers\":[\"esp_ai_speaker_1\"]," \
"\"name\":\"AI Speaker\"," \
"\"model\":\"ESP32 AI Speaker\"," \
"\"manufacturer\":\"DIY\"," \
"\"sw_version\":\"1.0\"" \
"}"

void ha_discovery_publish(void)
{
    /* ===== DEVICE STATE ===== */
    mqtt_app_publish(
        "homeassistant/sensor/ai_speaker/state/config",
        "{"
        "\"unique_id\":\"ai_speaker_state\","
        "\"name\":\"AI Speaker State\","
        "\"state_topic\":\"esp/ai_speaker/state\","
        "\"icon\":\"mdi:account-voice\","
        DEVICE_JSON
        "}",
        true
    );

    /* ===== ONLINE ===== */
    mqtt_app_publish(
        "homeassistant/binary_sensor/ai_speaker/online/config",
        "{"
        "\"unique_id\":\"ai_speaker_online\","
        "\"name\":\"AI Speaker Online\","
        "\"state_topic\":\"esp/ai_speaker/online\","
        "\"payload_on\":\"1\","
        "\"payload_off\":\"0\","
        "\"device_class\":\"connectivity\","
        DEVICE_JSON
        "}",
        true
    );

    /* ===== SERVER ===== */
    mqtt_app_publish(
        "homeassistant/binary_sensor/ai_speaker/server/config",
        "{"
        "\"unique_id\":\"ai_speaker_server\","
        "\"name\":\"AI Speaker Server\","
        "\"state_topic\":\"esp/ai_speaker/server\","
        "\"payload_on\":\"1\","
        "\"payload_off\":\"0\","
        "\"icon\":\"mdi:server-network\","
        DEVICE_JSON
        "}",
        true
    );

    /* ===== MICROPHONE ACTIVE ===== */
    mqtt_app_publish(
        "homeassistant/binary_sensor/ai_speaker/mic/config",
        "{"
        "\"unique_id\":\"ai_speaker_mic\","
        "\"name\":\"AI Speaker Microphone\","
        "\"state_topic\":\"esp/ai_speaker/mic\","
        "\"payload_on\":\"1\","
        "\"payload_off\":\"0\","
        "\"icon\":\"mdi:microphone\","
        DEVICE_JSON
        "}",
        true
    );

    /* ===== RMS LEVEL (MIC ACTIVITY) ===== */
    mqtt_app_publish(
        "homeassistant/sensor/ai_speaker/rms/config",
        "{"
        "\"unique_id\":\"ai_speaker_rms\","
        "\"name\":\"AI Speaker Mic Level\","
        "\"state_topic\":\"esp/ai_speaker/mic\","
        "\"value_template\":\"{{ value_json.level }}\","
        "\"unit_of_measurement\":\"rms\","
        "\"icon\":\"mdi:waveform\","
        DEVICE_JSON
        "}",
        true
    );

    /* ===== TALKING ===== */
    mqtt_app_publish(
        "homeassistant/binary_sensor/ai_speaker/talking/config",
        "{"
        "\"unique_id\":\"ai_speaker_talking\","
        "\"name\":\"AI Speaker Talking\","
        "\"state_topic\":\"esp/ai_speaker/talking\","
        "\"payload_on\":\"1\","
        "\"payload_off\":\"0\","
        "\"icon\":\"mdi:volume-high\","
        DEVICE_JSON
        "}",
        true
    );

    /* ===== SELF TEST ===== */
    mqtt_app_publish(
        "homeassistant/binary_sensor/ai_speaker/mic_ok/config",
        "{"
        "\"unique_id\":\"ai_speaker_mic_ok\","
        "\"name\":\"AI Speaker Microphone OK\","
        "\"state_topic\":\"esp/ai_speaker/selftest\","
        "\"value_template\":\"{{ value_json.mic }}\","
        "\"payload_on\":\"1\","
        "\"payload_off\":\"0\","
        "\"icon\":\"mdi:microphone-check\","
        DEVICE_JSON
        "}",
        true
    );

    mqtt_app_publish(
        "homeassistant/binary_sensor/ai_speaker/speaker_ok/config",
        "{"
        "\"unique_id\":\"ai_speaker_speaker_ok\","
        "\"name\":\"AI Speaker Audio Output OK\","
        "\"state_topic\":\"esp/ai_speaker/selftest\","
        "\"value_template\":\"{{ value_json.speaker }}\","
        "\"payload_on\":\"1\","
        "\"payload_off\":\"0\","
        "\"icon\":\"mdi:speaker-check\","
        DEVICE_JSON
        "}",
        true
    );

    /* ===== MEDIA PLAYER (READ-ONLY) - Makes it look like a Smart Speaker ===== */
    mqtt_app_publish(
        "homeassistant/media_player/ai_speaker/config",
        "{"
        "\"unique_id\":\"ai_speaker_media_player\","
        "\"name\":\"AI Speaker\","
        "\"state_topic\":\"esp/ai_speaker/talking\","
        "\"payload_playing\":\"1\","
        "\"payload_idle\":\"0\","
        "\"icon\":\"mdi:speaker-wireless\","
        DEVICE_JSON
        "}",
        true
    );

    /* ===== AUDIO OUTPUT OK (SPEAKER SELFTEST) ===== */
    mqtt_app_publish(
        "homeassistant/binary_sensor/ai_speaker/audio_ok/config",
        "{"
        "\"unique_id\":\"ai_speaker_audio_ok\","
        "\"name\":\"AI Speaker Audio Output OK\","
        "\"state_topic\":\"esp/ai_speaker/selftest\","
        "\"value_template\":\"{{ value_json.speaker }}\","
        "\"payload_on\":\"1\","
        "\"payload_off\":\"0\","
        "\"device_class\":\"sound\","
        DEVICE_JSON
        "}",
        true
    );

    /* ===== MICROPHONE OK (SELFTEST) ===== */
    mqtt_app_publish(
        "homeassistant/binary_sensor/ai_speaker/mic_ok_selftest/config",
        "{"
        "\"unique_id\":\"ai_speaker_mic_ok_selftest\","
        "\"name\":\"AI Speaker Microphone OK (Selftest)\","
        "\"state_topic\":\"esp/ai_speaker/selftest\","
        "\"value_template\":\"{{ value_json.mic }}\","
        "\"payload_on\":\"1\","
        "\"payload_off\":\"0\","
        DEVICE_JSON
        "}",
        true
    );
}
