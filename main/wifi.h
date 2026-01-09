#pragma once
#include "esp_err.h"

/**
 * Init WiFi STA and connect.
 * Blocks until IP is obtained.
 */
esp_err_t wifi_init_sta(const char *ssid, const char *password);
