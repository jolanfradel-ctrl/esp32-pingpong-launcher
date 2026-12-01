#ifndef MQTT_WIFI_H
#define MQTT_WIFI_H

#include <Arduino.h>

typedef void (*MqttMessageCallback)(const char* topic, const byte* payload, unsigned int length);
// A appeler une fois dans setup() : connecte le Wi-Fi puis le MQTT
void mqttWifiInit(const char* mqttServer, uint16_t mqttPort,
                  const char* mqttUser, const char* mqttPass,
                  const char* const* topics, size_t nTopics,
                  MqttMessageCallback callback);
// A appeler en boucle dans loop() : maintient la connexion + réception
void mqttWifiLoop();

// Envoie une chaîne de caractères sur un topic donné
bool mqttWifiPublish(const char* topic, const char* message);

// Etat de la connexion MQTT
bool mqttWifiConnected();

void mqttWifiStop();

#endif