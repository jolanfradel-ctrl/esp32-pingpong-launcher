

#define FIRMWARE_VERSION "0.0.0"

// ==== Configuration Wi-Fi ====
#define ssid     "moto g06"
#define password "67caca67" 

// ==== Configuration MQTT ====
#define mqtt_server "21f2976a53f440f5b67745ca8e8a14b9.s1.eu.hivemq.cloud"
#define mqtt_user "esp32"   
#define mqtt_pass "Esp32_Gps"

#define MQTT_TOPIC_OTA  "esp32/ota"
#define MQTT_TOPIC_CMD  "esp32/cmd"
#define MQTT_TOPIC_ESC1 "esp32/esc1"
#define MQTT_TOPIC_ESC2 "esp32/esc2"


#define PIN_ESC1 22
#define PIN_ESC2 23

#define Motor1_STEP_PIN 32
#define Motor1_DIR_PIN 33

#define Motor2_STEP_PIN 25
#define Motor2_DIR_PIN 26


#define TABLE_MQTT_HANDLE { \
    /* Topic          | Objet     | Handler    */ \
    { MQTT_TOPIC_ESC1,  &monESC1,   Handle_Esc }, \
    { MQTT_TOPIC_ESC2,  &monESC2,   Handle_Esc }, \
    { MQTT_TOPIC_OTA,   nullptr,    Handle_OTA }, \
}
