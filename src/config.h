#pragma once

#define FIRMWARE_VERSION "0.0.0"

// ==== Secrets : voir src/secret.h (ignoré par git) ====
#if __has_include("secret.h")
  #include "secret.h"
#else
  #define ssid        "YOUR_WIFI_SSID"
  #define password    "YOUR_WIFI_PASSWORD"
  #define mqtt_server "your-broker.s1.eu.hivemq.cloud"
  #define mqtt_user   "your_mqtt_user"
  #define mqtt_pass   "your_mqtt_password"
#endif

#define MQTT_TOPIC_OTA  "esp32/ota"
#define MQTT_TOPIC_CMD  "esp32/cmd"
#define MQTT_TOPIC_ESC1 "esp32/esc1"
#define MQTT_TOPIC_ESC2 "esp32/esc2"
#define MQTT_TOPIC_STEP1 "esp32/step1"
#define MQTT_TOPIC_STEP2 "esp32/step2"

#define PIN_ESC1 22
#define PIN_ESC2 23

#define Motor1_STEP_PIN 32
#define Motor1_DIR_PIN  33
#define Motor2_STEP_PIN 25
#define Motor2_DIR_PIN  26

#define TABLE_MQTT_HANDLE { \
    /* Topic          | Objet     | Handler    */ \
    { MQTT_TOPIC_ESC1,  &monESC1,   Handle_Esc }, \
    { MQTT_TOPIC_ESC2,  &monESC2,   Handle_Esc }, \
    { MQTT_TOPIC_STEP1, &monStep1,  Handle_Step }, \
    { MQTT_TOPIC_STEP2, &monStep2,  Handle_Step }, \
    { MQTT_TOPIC_OTA,   nullptr,    Handle_OTA }, \
}