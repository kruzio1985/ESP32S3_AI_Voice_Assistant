# ESP AI Speaker - AI Assistant Instructions

## Project Overview
ESP AI Speaker is an ESP32-S3 (N16R8) voice assistant with dual LED rings, OLED display, speaker/microphone, and web configuration interface. It integrates with Home Assistant via MQTT and communicates with a local server (192.168.1.24:8000) running Piper TTS, GPT-4, and DeepSeek for Polish language AI responses.

## Critical Hardware Constraints (NEVER MODIFY)
**GPIO pins are hardwired on the board - changing these will break the hardware:**
- **Speaker I2S (I2S_NUM_0)**: BCK=15, WS=16, DO=17
- **Microphone I2S (I2S_NUM_1)**: SCK=5, WS=4, SD=6
- **Buttons**: Wake=40, Mute=39, LED/Boot=0
- **I2C OLED**: SDA=41, SCL=42
- **Status LED ring (Ring 1)**: GPIO 14 (16 RGB LEDs)
- **Ambient LED ring (Ring 2)**: GPIO 12 (24 RGB LEDs)

## Architecture Overview

### Server-Based Design Philosophy
**The ESP32 is a thin client** - AI processing, TTS generation, and API key management all happen on the home server (192.168.1.24). The ESP32:
1. Captures wake word audio locally
2. Sends voice commands/questions to server via HTTP (port 9000 for AI, port 8000 for TTS)
3. Server processes with DeepSeek/GPT-4 (API keys stored server-side)
4. Server returns Polish text response
5. Server synthesizes speech with Piper TTS and streams audio back
6. ESP32 plays audio via I2S speaker

### Component Structure (components/)
- **audio_in**: I2S microphone capture (I2S_NUM_1, 16kHz)
- **audio_out**: I2S speaker output (I2S_NUM_0) + beep generation
- **buttons**: Three button handlers (wake/mute/LED)
- **led_rings**: Dual NeoPixel control (status + ambient, independent)
- **oled**: SSD1306 I2C display (128x64, status/messages)
- **wake_word**: Voice activity detection (placeholder for OpenWakeWord model)
- **mqtt**: Third-party ESP MQTT component (DO NOT modify)

### Main Application Files (main/)
**Core Subsystems:**
- **esp_ai_speaker.c**: Main `app_main()`, initialization sequence, event loop
- **mqtt.c/h**: MQTT client with callback-based API for Home Assistant (11+ event types)
- **web.c/h**: HTTP server (port 80) with session-based login and config API
- **ai_handler.c/h**: HTTP client for server AI endpoint (`/api/ask` on port 9000)
- **tts_handler.c/h**: TTS state machine (voice selection, server coordination)
- **tts.c/h**: HTTP client for Piper TTS streaming (`/api/tts` on port 8000)
- **ha_executor.c/h**: Polish voice command parser → Home Assistant MQTT service calls

**Smart Features & Integration:**
- **voice_feedback.c/h**: Audio feedback system (startup, listening, errors, etc.)
- **connectivity.c/h**: WiFi/MQTT failure monitoring and resilience
- **night_profile.c/h**: Time-based feature control (silence hours, reduced brightness)
- **ha_state.c/h**: Home Assistant state tracking and synchronization
- **ha_discovery.c/h**: Auto-discovery protocol for HA integration
- **automation.c/h**: Automation rules and triggers (experimental)
- **smart_features.c/h**: Advanced features like voice-triggered automations

**Utilities & Storage:**
- **wifi.c/h**: WiFi STA mode initialization
- **audio_storage.c/h**: Audio buffer management helpers
- **nvs_config.c/h**: Non-volatile storage for persistent configuration
- **config_store.c/h**: Configuration state management
- **sensor.c/h**: Sensor data collection and exposure
- **mem_optimization.c/h**: Memory efficiency helpers

### Initialization Order (CRITICAL - DO NOT REORDER)
```c
// From app_main() in esp_ai_speaker.c
1. NVS flash init (required for WiFi)
2. audio_out_init() - I2S duplex mode (speaker + mic)
3. audio_in_init() - confirms duplex ready
4. led_rings_init() + oled_init()
5. led_rings_idle() + startup beep
6. wifi_init() - STA mode, connects to "SGC" network
7. tts_init() - server at 192.168.1.24:8000
8. ai_handler_init(AI_MODEL_DEEPSEEK) - server at 192.168.1.24:9000
9. ha_executor_init() - MQTT broker 192.168.1.14:1883
10. mqtt_init() + callback registration
11. web_start() - HTTP server on port 80
12. wake_word_init() - VAD task on core 1
13. voice_feedback_init() - TTS playback feedback
14. connectivity_init() - WiFi/MQTT failure monitoring
15. night_profile_init() - Time-based feature control
16. Ready beep + led_rings_idle() + OLED status
17. Infinite loop (vTaskDelay)
```

## Key Data Flows

### Voice Feedback System (main/voice_feedback.*)
Provides contextual audio feedback using TTS:
```c
typedef enum {
    VF_STARTUP,              // Device starting up
    VF_READY,                // Device ready and listening
    VF_LISTENING,            // Captured audio, processing
    VF_SPEAKING,             // Playing response
    VF_ERROR,                // Error occurred
    VF_MQTT_CONNECTED,       // MQTT broker connected
    VF_WIFI_CONNECTED,       // WiFi connected
    VF_SYSTEM_UPDATE,        // System updating
    VF_NIGHT_MODE_ON,        // Night mode activated
    VF_NIGHT_MODE_OFF        // Night mode deactivated
} voice_feedback_type_t;

// Usage in code:
voice_feedback_play(VF_LISTENING);  // Plays TTS via audio_out
```

### Voice Command Pipeline
```
Microphone → I2S capture → Wake word detection (VAD)
  → ha_executor parse (Polish keywords: włącz/wyłącz/jasność)
    ├─ HA Command? → Direct MQTT service call to Home Assistant
    └─ General Question? → HTTP GET to server /api/ai?prompt=...
        → Server processes with DeepSeek/GPT-4
        → Polish text response → /api/tts (Piper)
        → WAV stream → I2S speaker
```

### LED Ring States (Independent Control)
**Status LED (Ring 1, 16 LEDs, GPIO 14):**
- `led_rings_idle()` → Blue at 18% brightness (inactive)
- `led_rings_listening()` → Blue 100% (capturing audio)
- `led_rings_speaking()` → Green (audio playback)
- `led_rings_inactive()` → Blue 18% (offline)

**Ambient LED (Ring 2, 24 LEDs, GPIO 12):**
- Controlled via Home Assistant MQTT topics
- `led_rings_ambient_set_color(r, g, b)` - set RGB values
- `led_rings_ambient_set_brightness(0-255)` - brightness scaling
- 10 preset colors available (warm white, cool white, red, green, etc.)

### MQTT Integration (Home Assistant)
**Subscribed Topics (RX from HA):**
- `homeassistant/speaker/tts` → Text for TTS playback
- `homeassistant/speaker/ambient/rgb` → "R,G,B" format (e.g., "255,100,50")
- `homeassistant/speaker/ambient/brightness` → "0-255"
- `homeassistant/speaker/ambient/cmd` → HA JSON command format
- Weather/time topics → OLED display
- Smart home events: door sensors, lock status, lights, temperature, smoke/leak detection

**Published Topics (TX to HA):**
- `homeassistant/speaker/status` → "idle", "playing", "listening", "error"
- `homeassistant/speaker/connected` → "online"/"offline" (retained, LWT)

**Home Automation Topics (Monitored for integration):**
- `homeassistant/lock/lower` → Lock status updates
- `homeassistant/sensor/door/*` → Door sensor events
- `homeassistant/light/*` → Light state changes
- `homeassistant/sensor/temp_*` → Temperature readings
- `homeassistant/binary_sensor/smoke` → Smoke detection
- `homeassistant/binary_sensor/leak_*` → Water leak detection
- `homeassistant/climate` → Climate/thermostat control

**Callback Pattern (see main/mqtt.c):**
```c
mqtt_set_tts_callback(on_mqtt_tts_received);
mqtt_set_ambient_rgb_callback(on_mqtt_ambient_rgb);
mqtt_set_ambient_brightness_callback(on_mqtt_ambient_brightness);
mqtt_set_text_display_callback(on_mqtt_text_display);
mqtt_set_lock_event_callback(on_mqtt_lock_event);
mqtt_set_door_event_callback(on_mqtt_door_event);
mqtt_set_light_event_callback(on_mqtt_light_event);
mqtt_set_sensor_event_callback(on_mqtt_sensor_event);
mqtt_set_climate_event_callback(on_mqtt_climate_event);
mqtt_set_night_profile_callback(on_mqtt_night_profile);
mqtt_set_time_sync_callback(on_mqtt_time_sync);
mqtt_set_led_scene_callback(on_mqtt_led_scene);
```

### Web Configuration Interface (main/web.c)
**Login Required:** `admin` / `admin12345` (session-based with 1hr timeout)

**Access:** `http://[DEVICE_IP]:80` (default WiFi network: SGC)

**API Endpoints:**
| Endpoint | Method | Purpose | Params |
|----------|--------|---------|--------|
| `/` | GET | Login page or dashboard (if authenticated) | - |
| `/api/login` | POST | Create session | `username`, `password` |
| `/api/logout` | POST | Destroy session | - |
| `/api/config` | GET | Get all config as JSON | - |
| `/api/wifi` | POST | Save WiFi settings | `ssid`, `password` |
| `/api/mqtt` | POST | Save MQTT settings | `broker`, `port`, `username`, `password` |
| `/api/tts` | POST | Save TTS settings | `endpoint`, `port`, `voice`, `speed`, `pitch` |
| `/api/led/status` | GET | Test status LED | `r`, `g`, `b` (0-255) |
| `/api/led/ambient` | GET | Test ambient LED | `r`, `g`, `b`, `brightness` (0-255) |
| `/api/reboot` | POST | Reboot device | - |

**Config Storage:** Currently in-RAM only. **TODO:** Migrate to NVS flash for persistence.

### Polish Voice Command Parsing (main/ha_executor.c)
Parses Polish voice commands into Home Assistant service calls:
```c
// Examples:
"Włącz światło w salonie" → light.living_room + turn_on
"Wyłącz lampę w sypialni" → light.bedroom + turn_off
"Ustaw jasność na 50" → light.* + brightness:50
"Temperatura 20" → climate.* + set_temperature:20
```
**Rooms:** salon, sypialnia, kuchnia, łazienka, hol
**Commands:** włącz/wlacz, wyłącz/wylacz, jasność/jasnosc, temperatura

## Development Patterns

### ESP-IDF Logging
```c
#define TAG "COMPONENT_NAME"
ESP_LOGI(TAG, "Info message");   // Green in monitor
ESP_LOGW(TAG, "Warning");        // Yellow
ESP_LOGE(TAG, "Error");          // Red
ESP_LOGD(TAG, "Debug");          // Gray (only if log level set)
```

### Memory Allocation (ESP32-specific)
```c
// Use heap_caps_malloc for DMA-capable buffers (I2S audio)
int16_t *buf = heap_caps_malloc(size, MALLOC_CAP_DEFAULT);
// Always free when done
free(buf);
```

### I2S Audio Patterns
```c
// Duplex mode (speaker + mic) - see audio_out.c
i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
i2s_set_pin(I2S_NUM_0, &pin_config);

// Streaming audio
size_t bytes_written;
i2s_write(I2S_PORT, audio_data, length, &bytes_written, portMAX_DELAY);
```

### HTTP Client (ESP-IDF)
```c
// Pattern used in ai_handler.c and tts.c for server communication
esp_http_client_config_t cfg = {
    .url = "http://192.168.1.24:9000/api/ask?prompt=...",  // or :8000/api/tts for TTS
    .method = HTTP_METHOD_GET,
    .event_handler = http_event_handler,
    .timeout_ms = 10000
};
esp_http_client_handle_t client = esp_http_client_init(&cfg);
esp_http_client_perform(client);
// Stream data in HTTP_EVENT_ON_DATA callback - do NOT buffer
// (audio is streamed directly to I2S in callback)
esp_http_client_cleanup(client);
```

### Async Event Patterns (CRITICAL for Stability)
```c
// MQTT callbacks run in event loop - DO NOT block or call blocking functions
// BAD - will cause watchdog timeout:
static void on_mqtt_tts_received(const char *text, int len) {
    tts_handler_play(text);  // Blocks waiting for server response!
}

// GOOD - queue the event and return immediately:
static void on_mqtt_tts_received(const char *text, int len) {
    tts_event_t evt = {.type = TTS_PLAY, ...};
    xQueueSend(tts_queue, &evt, 0);  // Fire and forget
    return;  // Return immediately to MQTT loop
}

// Then handle in a dedicated task:
void tts_task(void *arg) {
    while (1) {
        tts_event_t evt;
        xQueueReceive(tts_queue, &evt, portMAX_DELAY);
        // Can block here safely
        tts_handler_play(evt.text);
    }
}
```

## Build & Flash Workflow

### Prerequisites
- ESP-IDF v5.x (set up environment first)
- Device connected to COM13 (see tasks.json)

### VS Code Tasks (PREFERRED - Already Configured)
Open Command Palette (Ctrl+Shift+P) and search "Run Task":
- **"Build, flash and monitor ESP32"** - Full pipeline: clean build → flash → serial monitor
- **"Build ESP32"** - Compilation only (fast for code changes)
- **"Flash ESP32"** - Flash only (must build first)
- **"Monitor ESP32"** - Serial output only (useful for debugging running device)

### Commands (PowerShell - If Not Using Tasks)
```powershell
# Clean build (when changing CMakeLists.txt or menuconfig)
idf.py clean ; idf.py build

# Build only
idf.py build

# Flash to device (COM13)
idf.py -p COM13 flash

# Monitor serial output (Ctrl+] to exit)
idf.py -p COM13 monitor

# All-in-one (build, flash, monitor)
idf.py -p COM13 clean build flash monitor
```

### Custom Build Scripts
- **build.ps1**: PowerShell build script (sets up paths, runs idf.py build)
- **rebuild_and_flash.ps1**: Clean rebuild and flash sequence
- **build.bat**: Batch script alternative for Windows CMD

### When to Clean Build
Clean builds required when:
- Adding/removing source files in CMakeLists.txt
- Changing component dependencies
- Modifying build configuration (menuconfig)
- Mysterious linker errors after major changes

For regular code edits: `idf.py build` is sufficient (incremental).

### Debugging
**Serial Monitor (Critical for development):**
```
Device: COM13 (USB-C connection)
Baud: 115200 (auto-detected by idf.py monitor)
Colors: ESP_LOGI=green, ESP_LOGW=yellow, ESP_LOGE=red
Exit: Ctrl+] to exit monitor
```

**Important Log Messages to Look For:**
- `"Got IP: ..."` → WiFi connected successfully
- `"MQTT_EVENT_CONNECTED"` → MQTT broker connected
- `"Web server started at http://..."` → Web interface ready
- `"[AI] Connected to server"` → AI handler ready
- `"Voice feedback initialized"` → Audio feedback system ready
- `"Connectivity initialized"` → Monitoring WiFi/MQTT health

**Common Debugging Patterns:**
```c
// Log with timestamp and component context
ESP_LOGI(TAG, "[%d ms] Event: %s", (int)xTaskGetTickCount()/1000, event_name);

// Log data structures
ESP_LOGI(TAG, "Config: ssid=%s, broker=%s:%d", ssid, broker_host, broker_port);

// Conditional logging for frequent events (avoid spam)
if (i % 100 == 0) {  // Log every 100th occurrence
    ESP_LOGD(TAG, "Processed %d frames", i);
}
```

**Memory Debugging:**
```c
// Check heap status (useful when memory is tight)
heap_caps_print_heap_info(MALLOC_CAP_DEFAULT);
ESP_LOGI(TAG, "Free heap: %d bytes", esp_get_free_heap_size());
```

## Configuration Management

### Current State (Hardcoded)
**WiFi (main/esp_ai_speaker.c):**
```c
#define WIFI_SSID "SGC"
#define WIFI_PASSWORD "KruziO2023?"
```

**MQTT (main/mqtt.c):**
```c
Broker: 192.168.1.14:1883
Username: wmbus
Password: 1234
```

**Server (main/ai_handler.c, main/tts.c):**
```c
Base IP: 192.168.1.24
AI Endpoint: port 9000 (/api/ask - DeepSeek/GPT-4)
TTS Endpoint: port 8000 (/api/tts - Piper text-to-speech)
```

### Migration TODO
Move all configuration to NVS flash storage:
```c
// Pattern to implement (see main/web.c for partial NVS usage)
#include "nvs_flash.h"
#include "nvs.h"

nvs_handle_t handle;
nvs_open("config", NVS_READWRITE, &handle);
nvs_set_str(handle, "wifi_ssid", ssid);
nvs_commit(handle);
nvs_close(handle);
```

## Common Pitfalls & Gotchas

1. **DO NOT modify GPIO pins** - they are hardwired. Component init functions use #defines from headers.
2. **Initialization order matters** - NVS must be initialized before WiFi, audio_out before audio_in (duplex mode).
3. **LED rings are independent** - Ring 1 (status) and Ring 2 (ambient) have separate APIs, do not cross them.
4. **MQTT component is third-party** - Located in `components/mqtt/`, treat as read-only. Use wrapper in `main/mqtt.c`.
5. **Web server config is in-RAM** - Changes lost on reboot until NVS integration is complete.
6. **Multiple server endpoints** - AI uses port 9000 (/api/ask), TTS uses port 8000 (/api/tts). Update both when changing servers.
7. **Polish language only** - Voice commands and TTS use Polish (pl_PL). String literals require UTF-8: `const char *cmd = "Włącz"`.
8. **I2S duplex quirk** - audio_out_init() sets up both TX and RX; audio_in_init() just confirms it's ready.
9. **Wake word is placeholder** - Currently just VAD (energy threshold), OpenWakeWord model integration pending.
10. **Voice feedback is TTS-driven** - `voice_feedback_play()` calls tts_handler to synthesize messages. Cannot be called from callbacks.
11. **MQTT callbacks are async** - Executed in MQTT event loop, do NOT block. Use event queues for long operations.
12. **Connectivity monitoring** - `connectivity.c` tracks WiFi/MQTT failures. Check `connectivity_get_failures()` before critical operations.
13. **Night profile affects all features** - `night_profile_init()` may disable audio/TTS based on time. Check active status before playing feedback.
14. **Memory constraints** - ESP32-S3 has 16MB but limited heap. Use `heap_caps_malloc()` for DMA buffers, always free audio buffers promptly.

## External Dependencies

### Home Server (192.168.1.24)
Required endpoints with expected behavior:
- `GET /api/ask?prompt=<text>` → Plain text response (returns Polish AI response from DeepSeek/GPT-4)
  - Response should be UTF-8 encoded Polish text
  - Used by: ai_handler.c
- `GET /api/tts?text=<text>&voice=pl_PL-gov_pl` → WAV audio stream (Piper TTS)
  - Response: Raw PCM audio 16kHz 16-bit mono (streamed directly to I2S)
  - Used by: tts.c
- **Port 9000** for AI endpoint
- **Port 8000** for TTS endpoint

### Home Assistant (192.168.1.14:8123)
MQTT broker configuration:
- **Address**: 192.168.1.14
- **MQTT Port**: 1883
- **Username**: wmbus
- **Password**: 1234
- Publishes availability, subscribes to light/lock/sensor topics

### Managed Components (DO NOT modify)
- `espressif__led_strip`: NeoPixel RMT driver (GPIO 14 and 12)
- `espressif__cjson`: JSON parsing (used in web.c, mqtt.c, ha_executor.c)
- `components/mqtt`: ESP-IDF MQTT client library (handles reconnection, QoS)

### Build Dependencies
- **ESP-IDF v5.3.1** (configured in build.ps1)
- **CMake 3.24.0**
- **Ninja 1.11.1**
- **Python 3.11** (via IDF environment)

## Reference Files
- **START_HERE.md**: User setup guide
- **IMPLEMENTATION_STATUS.md**: Feature completion checklist
- **WEB_SERVER.md**: Web API documentation
- **SERVER_ARCHITECTURE.md**: Server-side integration details
- **QUICK_SETUP.md**: Quick login/config guide
