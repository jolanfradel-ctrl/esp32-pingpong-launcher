# ESP32 Ping-Pong Ball Launcher

ESP32 firmware (PlatformIO / Arduino) for a ping-pong ball launcher.
Reuses the OOP modules of my [ESP32 USV autopilot](https://github.com/jolanfradel-ctrl/esp32-usv-autopilot).

## Features
- Stepper drivers with acceleration ramps (`Step`)
- 2 ESC outputs controlled over MQTT
- MQTT over Wi-Fi (HiveMQ Cloud, TLS)
- OTA firmware updates over Wi-Fi

## In progress
- TMC2209 configuration over UART

## Build
```bash
pio run
```

## Configuration
Copy your credentials into `src/secret.h` (git-ignored):
```cpp
#define ssid        "YOUR_WIFI_SSID"
#define password    "YOUR_WIFI_PASSWORD"
#define mqtt_server "your-broker.s1.eu.hivemq.cloud"
#define mqtt_user   "your_mqtt_user"
#define mqtt_pass   "your_mqtt_password"
```
Without it, `src/config.h` falls back to placeholder values (the project still compiles).

## MQTT topics
`esp32/esc1`, `esp32/esc2`, `esp32/cmd`, `esp32/ota`
