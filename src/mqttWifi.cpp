#include "mqttWifi.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

static WiFiClientSecure wifiClient;
static PubSubClient     mqttClient(wifiClient);

static const char*          _mqttUser = nullptr;
static const char*          _mqttPass = nullptr;
static const char* const*   _topics   = nullptr;
static size_t               _nTopics  = 0;

static String               _clientId;
static unsigned long        _lastAttempt = 0;
static const unsigned long  _retryInterval = 5000;

static bool connectMqtt() {
    if (mqttClient.connected()) return true;
    if (WiFi.status() != WL_CONNECTED) return false;

    unsigned long now = millis();
    if (now - _lastAttempt < _retryInterval) return false;
    _lastAttempt = now;

    if (_clientId.length() == 0) {
        _clientId = "ESP32_" + String((uint32_t)ESP.getEfuseMac(), HEX);
    }

    Serial.print(">>> MQTT: connexion... ");
    bool ok = mqttClient.connect(_clientId.c_str(), _mqttUser, _mqttPass);

    if (ok) {
        Serial.println("OK");
        for (size_t i = 0; i < _nTopics; i++) {
            mqttClient.subscribe(_topics[i]);
        }
    } else {
        Serial.print("ECHEC, rc=");
        Serial.println(mqttClient.state());
    }
    return ok;
}

void mqttWifiInit(const char* mqttServer, uint16_t mqttPort,
                  const char* mqttUser, const char* mqttPass,
                  const char* const* topics, size_t nTopics,
                  MqttMessageCallback callback) {

    _mqttUser = mqttUser;
    _mqttPass = mqttPass;
    _topics   = topics;
    _nTopics  = nTopics;

    wifiClient.setInsecure();  // à remplacer par setCACert en prod
    mqttClient.setServer(mqttServer, mqttPort);
    mqttClient.setBufferSize(1024);
    mqttClient.setCallback(callback);

    connectMqtt();
}

void mqttWifiLoop() {
    if (!mqttClient.connected()) {
        connectMqtt();
        return;
    }
    mqttClient.loop();
}

bool mqttWifiPublish(const char* topic, const char* message) {
    if (!mqttClient.connected()) return false;
    return mqttClient.publish(topic, message);
}

bool mqttWifiConnected() {
    return mqttClient.connected();
}

void mqttWifiStop() {
    mqttClient.disconnect();
    wifiClient.stop();
}