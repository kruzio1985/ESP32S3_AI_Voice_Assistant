idf_component_register(
    SRCS "ha_discovery.c"
    INCLUDE_DIRS "."
    REQUIRES mqtt_app mqtt cjson
)