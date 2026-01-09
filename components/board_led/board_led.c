#include "board_led.h"
#include "led_strip.h"
#include "esp_log.h"

static const char *TAG = "BOARD_LED";

/* ===== WS2812 HANDLE ===== */
static led_strip_handle_t s_strip = NULL;
static led_state_t s_state = LED_BOOT;

/* ===== UTILS ===== */
static inline uint8_t scale(uint8_t v, uint8_t brightness)
{
    return (v * brightness) / 255;
}

static void set_rgb(uint8_t r, uint8_t g, uint8_t b, uint8_t brightness)
{
    if (!s_strip) return;

    led_strip_set_pixel(
        s_strip,
        0,
        scale(r, brightness),
        scale(g, brightness),
        scale(b, brightness)
    );
    led_strip_refresh(s_strip);
}

/* ============================================================
 *  DIRECT RGB CONTROL
 *  ⚠️ NIE MOŻE NADPISYWAĆ ERROR / OK
 * ============================================================ */
void board_led_set_rgb(uint8_t r, uint8_t g, uint8_t b, uint8_t brightness)
{
    if (!s_strip) return;

    /* 🔴 nie nadpisuj stanów krytycznych */
    if (s_state == LED_ERROR || s_state == LED_OK)
        return;

    set_rgb(r, g, b, brightness);
}

/* ===== INIT ===== */
void board_led_init(int gpio)
{
    led_strip_config_t strip_config = {
        .strip_gpio_num = gpio,
        .max_leds = 1,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
        .flags.invert_out = false,
    };

    led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10 * 1000 * 1000, // 10 MHz
        .mem_block_symbols = 64,
        .flags.with_dma = false,
    };

    esp_err_t err = led_strip_new_rmt_device(
        &strip_config,
        &rmt_config,
        &s_strip
    );

    if (err != ESP_OK || !s_strip) {
        ESP_LOGE(TAG, "WS2812 init failed (%d)", err);
        return;
    }

    s_state = LED_BOOT;
    set_rgb(0, 0, 255, 120);

    ESP_LOGI(TAG, "WS2812 ready on GPIO %d", gpio);
}

/* ============================================================
 *  STATE MACHINE
 *  PRIORYTETY:
 *   ERROR  > OK > SPEAKER > MIC > IDLE
 * ============================================================ */
void board_led_set_state(led_state_t state)
{
    /* 🔴 ERROR ma absolutny priorytet - CHYBA ŻE status_held (manualne sprawdzenie) */
    if (s_state == LED_ERROR && state != LED_ERROR) {
        /* Silently ignore - transient errors during audio are normal */
        return;
    }

    /* 🟢 OK blokuje idle / mic (ale nie ERROR ani inne stany) */
    if (s_state == LED_OK &&
        (state == LED_IDLE || state == LED_MIC_IDLE)) {
        return;
    }

    s_state = state;

    switch (state) {

    case LED_BOOT:
        set_rgb(0, 0, 255, 120);
        break;

    case LED_IDLE:
        set_rgb(0, 0, 255, 30);
        break;

    case LED_MIC_IDLE:
        set_rgb(160, 0, 160, 40);
        break;

    case LED_MIC_ACTIVE:
        set_rgb(255, 0, 255, 200);
        break;

    case LED_SPEAKER_ACTIVE:
        set_rgb(255, 200, 0, 220);
        break;

    case LED_OK:
        set_rgb(0, 255, 0, 200);
        break;

    case LED_ERROR:
        set_rgb(255, 0, 0, 255);
        break;

    default:
        set_rgb(0, 0, 0, 0);
        break;
    }
}

/* ============================================================
 *  MIC LEVEL (RMS → JASNOŚĆ)
 *  DZIAŁA TYLKO W LED_MIC_ACTIVE
 * ============================================================ */
void board_led_set_mic_level(uint8_t level)
{
    if (!s_strip) return;
    if (s_state != LED_MIC_ACTIVE) return;

    set_rgb(255, 0, 255, level);
}
/* ============================================================
 *  FORCE RESET (BYPASS STATE MACHINE)
 *  Breaks out of LED_OK/LED_ERROR state when needed
 * ============================================================ */
void board_led_force_reset(led_state_t target_state)
{
    /* Force reset state and apply new state */
    s_state = LED_IDLE;  /* Reset to neutral */
    board_led_set_state(target_state);  /* Now state machine allows transition */
}