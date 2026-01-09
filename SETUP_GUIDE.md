# ESP AI Speaker - Setup Guide

## Step 1: Clone and Configure

```bash
git clone https://github.com/yourusername/esp-ai-speaker.git
cd esp-ai-speaker
```

## Step 2: Create Local Configuration

```bash
cp main/config_template.h main/config.h
```

## Step 3: Edit config.h with Your Values

```cpp
#define WIFI_SSID     "Your_WiFi_Name"
#define WIFI_PASSWORD "Your_WiFi_Password"
#define MQTT_BROKER_IP    "192.168.1.100"    // Your MQTT broker
#define MQTT_BROKER_PORT  1883
#define MQTT_USERNAME     "mqtt_user"
#define MQTT_PASSWORD     "mqtt_password"
#define HTTP_AUDIO_SERVER_IP   "192.168.1.200"
#define HTTP_AUDIO_SERVER_PORT 9000
```

## Step 4: Install Dependencies

Ensure you have ESP-IDF v5.3.1 or later installed:

```bash
python -m pip install --upgrade pip
python -m pip install idf-env
```

## Step 5: Build the Project

### Option A: Using Scripts (Windows)
```powershell
.\build_with_env.ps1
```

### Option B: Using IDF Directly
```bash
idf.py build
```

## Step 6: Flash to Device

### Option A: Using Scripts (Windows)
```powershell
.\flash_with_env.ps1 -port COM3
```

### Option B: Using IDF Directly
```bash
idf.py -p COM3 flash
```

Replace `COM3` with your actual COM port.

## Step 7: Monitor Serial Output

### Option A: Using Scripts (Windows)
```powershell
.\monitor_with_env.ps1 -port COM3
```

### Option B: Using IDF Directly
```bash
idf.py -p COM3 monitor
```

Expected output:
```
[MAIN] WiFi started, connecting...
[MAIN] WiFi connected (GOT IP)
[MQTT_APP] Connecting to MQTT broker...
[MQTT_APP] MQTT connected!
```

## Troubleshooting

### WiFi Connection Issues
- Verify SSID and password in config.h
- Check WiFi signal strength
- Try connecting with 2.4GHz band (5GHz may not be supported)

### MQTT Connection Failed
- Check MQTT broker IP address
- Verify MQTT service is running
- Check username and password credentials
- Test MQTT connection with: `mosquitto_sub -h 192.168.1.100 -u mqtt_user -P mqtt_password -t test`

### Build Errors
- Clean build: `idf.py fullclean && idf.py build`
- Check ESP-IDF version: `idf.py --version`
- Update components: `idf.py update-components`

## First Run Checklist

- [ ] WiFi credentials configured
- [ ] MQTT broker IP and credentials configured
- [ ] Audio server IP configured (if used)
- [ ] Device flashed successfully
- [ ] Serial monitor shows no errors
- [ ] Device connects to WiFi
- [ ] Device connects to MQTT broker
- [ ] LED displays correct status colors
- [ ] Home Assistant discovers device (if configured)

## Additional Resources

- [ESP-IDF Documentation](https://docs.espressif.com/projects/esp-idf/)
- [Home Assistant MQTT Integration](https://www.home-assistant.io/integrations/mqtt/)
- [PubSubClient Library](https://github.com/knolleary/pubsubclient)

## Support

For issues, please check:
1. Serial monitor output for error messages
2. Build log for compilation errors
3. Network connectivity (WiFi + MQTT)
4. Configuration values match your setup
