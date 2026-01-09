# ESP32S3 AI Voice Assistant

 **Polish Voice-Controlled AI Assistant for Home Assistant**

A sophisticated ESP32-S3 based voice assistant that integrates seamlessly with Home Assistant via MQTT. Features dual LED rings for visual feedback, OLED status display, and Polish language support through local AI processing.

##  Features

### Core Functionality
-  **Voice Input**: High-quality microphone recording with wake word detection
-  **Audio Output**: I2S speaker for real-time response playback
-  **AI Processing**: Integration with local DeepSeek/GPT-4 server
-  **WiFi Connectivity**: Reliable STA mode with automatic reconnection
-  **MQTT Integration**: Direct integration with Home Assistant

### Hardware Features
-  **Dual LED Rings**: Status ring (16 RGB) + Ambient ring (24 RGB)
-  **OLED Display**: 128x64 SSD1306 status display
-  **Hardware Controls**: Wake button, Mute button, Boot LED
-  **Secure Configuration**: NVS flash storage with encryption

### Smart Features
-  **Home Automation**: Voice commands for lights, locks, sensors
-  **Night Mode**: Time-based feature control
-  **Status Monitoring**: Real-time device state via MQTT
-  **Auto-Discovery**: Home Assistant compatible protocol
-  **Polish Language**: Full Polish language support

##  Hardware Requirements

### Board
- **ESP32-S3 (N16R8)** - 16MB Flash, 8MB PSRAM
- USB-C for power and programming

### Audio
- I2S Microphone (I2S_NUM_1)
- I2S Speaker amplifier (I2S_NUM_0)

### Display & LEDs
- SSD1306 OLED 128x64 (I2C)
- WS2812B RGB LEDs (NeoPixel)

### Communication
- WiFi (built-in ESP32)
- MQTT broker (Home Assistant or separate)

##  Quick Start

### 1. Configure Credentials

```bash
cp main/config_template.h main/config.h
```

Edit `main/config.h`:
```c
#define WIFI_SSID           "Your_Network"
#define WIFI_PASSWORD       "Your_Password"
#define MQTT_BROKER_IP      "192.168.1.X"
#define MQTT_USERNAME       "mqtt_user"
#define MQTT_PASSWORD       "mqtt_pass"
```

### 2. Build
```bash
idf.py build
```

### 3. Flash
```bash
idf.py -p /dev/ttyUSB0 flash
```

### 4. Monitor
```bash
idf.py -p /dev/ttyUSB0 monitor
```

##  MQTT Topics

**Published:**
- `homeassistant/speaker/status`  Device state
- `homeassistant/speaker/connected`  Online/offline (LWT)

**Subscribed:**
- `homeassistant/speaker/tts`  Text to speak
- `homeassistant/speaker/ambient/rgb`  "R,G,B" colors
- `homeassistant/speaker/command`  Commands

##  Documentation

- [SETUP_GUIDE.md](SETUP_GUIDE.md) - Installation instructions
- [Components](components/) - Component documentation
- [.github/copilot-instructions.md](.github/copilot-instructions.md) - Development guide

##  Security

 Important:
- Never commit `config.h` (it's in .gitignore)
- Use strong MQTT passwords
- AI service keys stay on local server

##  License

MIT License

##  Acknowledgments

- ESP-IDF Framework
- Home Assistant Community
- PubSubClient library

---

**Status**: Production Ready   
**ESP-IDF**: v5.3.1+  
**Board**: ESP32-S3 (N16R8)
