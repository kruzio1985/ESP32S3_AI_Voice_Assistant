#pragma once
#include <stdbool.h>

void mqtt_app_init(
    const char *broker,
    int port,
    const char *client_id,
    const char *username,
    const char *password
);

void mqtt_app_start(void);
bool mqtt_app_is_connected(void);

void mqtt_app_publish(
    const char *topic,
    const char *payload,
    bool retain
);
