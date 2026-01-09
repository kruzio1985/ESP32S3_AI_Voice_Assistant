/**
 * @file config_template.h
 * @brief Configuration template for ESP AI Speaker
 * 
 * IMPORTANT: Copy this file to config.h and fill in your actual values:
 * cp config_template.h config.h
 */

#ifndef CONFIG_TEMPLATE_H
#define CONFIG_TEMPLATE_H

/* ===== WiFi Configuration ===== */
#define WIFI_SSID     "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

/* ===== MQTT Broker Configuration ===== */
#define MQTT_BROKER_IP    "192.168.x.x"      // Your MQTT broker IP
#define MQTT_BROKER_PORT  1883
#define MQTT_USERNAME     "your_mqtt_user"
#define MQTT_PASSWORD     "your_mqtt_password"

/* ===== HTTP Audio Server Configuration ===== */
#define HTTP_AUDIO_SERVER_IP   "192.168.x.x"  // Your audio server IP
#define HTTP_AUDIO_SERVER_PORT 9000
#define HTTP_AUDIO_PATH        "/api/ask"

#endif // CONFIG_TEMPLATE_H
