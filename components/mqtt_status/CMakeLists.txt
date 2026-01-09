idf_component_register(
    SRCS "mqtt_status.c"
    INCLUDE_DIRS "."
    REQUIRES mqtt espressif__cjson mqtt_app
)
