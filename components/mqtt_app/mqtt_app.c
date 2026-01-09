#include "mqtt_app.h"
#include "mqtt_client.h"
#include "esp_log.h"
#include <stdio.h>

static const char *TAG = "MQTT_APP";

static esp_mqtt_client_handle_t client = NULL;
static bool connected = false;

/* Forward declaration to avoid circular dependency */
extern void mqtt_status_flush_rms(void);

static void mqtt_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    esp_mqtt_event_handle_t e = data;

    switch (e->event_id) {
    case MQTT_EVENT_CONNECTED:
        connected = true;
        ESP_LOGI(TAG, "connected");
        mqtt_status_flush_rms();  /* Publish buffered RMS on connect */
        break;

    case MQTT_EVENT_DISCONNECTED:
        connected = false;
        ESP_LOGW(TAG, "disconnected");
        break;

    default:
        break;
    }
}

void mqtt_app_init(
    const char *broker,
    int port,
    const char *client_id,
    const char *username,
    const char *password
)
{
    char uri[128];
    snprintf(uri, sizeof(uri), "mqtt://%s:%d", broker, port);

    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = uri,

        .credentials.client_id = client_id,
        .credentials.username = username,
        .credentials.authentication.password = password,

        /* ===== KLUCZOWE DODATKI ===== */
        .session.keepalive = 180,              // 🔥 zapobiega PING timeout
        .session.disable_clean_session = false,
        .network.disable_auto_reconnect = false,
        /* =========================== */
    };

    client = esp_mqtt_client_init(&cfg);
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event, NULL);
}

void mqtt_app_start(void)
{
    if (client) {
        esp_mqtt_client_start(client);
        ESP_LOGI(TAG, "MQTT client started (keepalive=180s)");
    }
}

bool mqtt_app_is_connected(void)
{
    return connected;
}

void mqtt_app_publish(const char *topic, const char *payload, bool retain)
{
    if (!connected || !client) return;

    esp_mqtt_client_publish(
        client,
        topic,
        payload,
        0,      // auto length
        1,      // QoS 1
        retain
    );
}
