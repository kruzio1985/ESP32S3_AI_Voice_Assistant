idf_component_register(
    SRCS "main.c" "wifi.c" "http_audio.c" 
    INCLUDE_DIRS "."
    REQUIRES
        audio_out
        audio_in
        board_led
        buttons
        mqtt_app
        mqtt_status
        ha
        esp_wifi
        nvs_flash
        freertos
        log
        esp_http_client
        driver
)


