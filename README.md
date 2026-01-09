# ESP AI Speaker

AI-powered voice control speaker for Home Assistant using ESP32, MQTT, and audio processing.

## Features

- **Voice Control**: Record and process voice commands
- **Home Assistant Integration**: Direct MQTT integration with HA
- **Audio I/O**: Microphone input and speaker output
- **LED Feedback**: Status indication via RGB LED
- **Button Control**: Hardware buttons for recording and status
- **OTA Updates**: Support for over-the-air firmware updates

## Hardware Requirements

- ESP32 (or compatible)
- Microphone
- Speaker/Audio output
- RGB LED
- Buttons (push-buttons)
- WiFi connectivity

## Software Setup

### 1. Configure WiFi and MQTT

Copy the configuration template to create your local config:

```bash
cp main/config_template.h main/config.h
```

Edit `main/config.h` and fill in your actual values:
- **WIFI_SSID**: Your WiFi network name
- **WIFI_PASSWORD**: Your WiFi password
- **MQTT_BROKER_IP**: Your MQTT broker IP address
- **MQTT_USERNAME**: MQTT broker username
- **MQTT_PASSWORD**: MQTT broker password
- **HTTP_AUDIO_SERVER_IP**: Your audio server IP (for voice processing)

### 2. Build

```bash
./build_with_env.ps1
```

Or using ESP-IDF directly:
```bash
idf.py build
```

### 3. Flash to Device

```bash
./flash_with_env.ps1 -port COM3
```

Or using ESP-IDF:
```bash
idf.py -p COM3 flash
```

### 4. Monitor Serial Output

```bash
./monitor_with_env.ps1 -port COM3
```

## Component Architecture

- **mqtt_app**: MQTT client communication
- **mqtt_status**: Status publishing to Home Assistant
- **audio_in**: Microphone input and processing
- **audio_out**: Speaker output and beeping
- **board_led**: RGB LED control
- **buttons**: Hardware button handling
- **ha**: Home Assistant discovery and integration
- **http_audio**: HTTP client for audio server communication

## Home Assistant Integration

The device publishes status and subscribes to commands via MQTT:

**Topics:**
- `esp_ai_speaker/status` - Device status
- `esp_ai_speaker/audio` - Audio data
- `esp_ai_speaker/led` - LED control commands
- `esp_ai_speaker/command` - Voice commands

## Security Notes

⚠️ **IMPORTANT**: 
- Never commit your WiFi password or MQTT credentials to version control
- Use `config.h` for local configuration (already in .gitignore)
- Use strong MQTT passwords
- Consider using Home Assistant's built-in encryption for MQTT

## Development

### Adding New Features

1. Create new component in `components/`
2. Add CMakeLists.txt with proper dependencies
3. Register in main `CMakeLists.txt`

### Troubleshooting

- Check WiFi connection: Monitor serial output for connection messages
- MQTT connection issues: Verify broker IP, username, and password
- Audio problems: Check microphone and speaker pins in configuration

## License

[Add your license here]

## Contributing

[Add contribution guidelines]
