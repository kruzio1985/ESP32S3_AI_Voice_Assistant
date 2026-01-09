#include "buttons.h"
#include "driver/gpio.h"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TAG "BUTTONS"

/* ===== PINY ===== */
#define BTN_RECORD  40  // GPIO 40 = Record trigger
#define BTN_LED     0   // GPIO 0 = STATUS (strap pin!)
/* ================= */

static button_cb_t record_cb = NULL;
static button_cb_t led_press_cb    = NULL;
static button_cb_t led_release_cb  = NULL;

/* ===== BUTTON TASK ===== */
static void button_task(void *arg)
{
    bool last_record = true;
    bool last_led    = true;

    /* wait until system is stable */
    vTaskDelay(pdMS_TO_TICKS(500));
    ESP_LOGI(TAG, "Buttons ready");

    while (1) {

        bool record = gpio_get_level(BTN_RECORD);
        bool led    = gpio_get_level(BTN_LED);

        /* RECORD */
        if (!record && last_record && record_cb) {
            ESP_LOGI(TAG, "🎙️ RECORD pressed (GPIO 40)");
            record_cb();
        }

        /* STATUS PRESS */
        if (!led && last_led && led_press_cb) {
            ESP_LOGI(TAG, "ℹ️ STATUS press (GPIO 0)");
            led_press_cb(); // execute LED press callback
        }

        /* STATUS RELEASE */
        if (led && !last_led && led_release_cb) {
            ESP_LOGI(TAG, "ℹ️ STATUS release (GPIO 0)");
            led_release_cb(); // execute LED release callback
        }

        last_record = record;
        last_led    = led;

        vTaskDelay(pdMS_TO_TICKS(30)); // debounce
    }
}

void buttons_init(void)
{
    ESP_LOGI(TAG, "Init buttons");

    gpio_config_t io = {
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask =
            (1ULL << BTN_RECORD) |
            (1ULL << BTN_LED),
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&io));

    xTaskCreate(
        button_task,
        "buttons_task",
        6000,
        NULL,
        10,
        NULL
    );
}

/* ===== CALLBACK REG ===== */

void buttons_set_wake_cb(button_cb_t cb)   { /* unused */ }

void buttons_set_record_cb(button_cb_t cb)
{
    record_cb = cb;
}

void buttons_set_led_press_cb(button_cb_t cb)
{
    led_press_cb = cb;
}

void buttons_set_led_release_cb(button_cb_t cb)
{
    led_release_cb = cb;
}
