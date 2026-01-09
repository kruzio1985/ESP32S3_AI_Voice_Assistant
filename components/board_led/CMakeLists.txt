idf_component_register(
    SRCS "board_led.c"
    INCLUDE_DIRS "."
    REQUIRES led_strip esp_driver_rmt
)
