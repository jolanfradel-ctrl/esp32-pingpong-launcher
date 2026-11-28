#ifndef OTA_MANAGER_H
#define OTA_MANAGER_H

#include <Arduino.h>

// Lance une mise à jour OTA à partir d'une URL HTTP(S) pointant vers un .bin
// Retourne true si la mise à jour a réussi (l'ESP32 redémarre automatiquement)
bool otaUpdateFromUrl(const String& url);

#endif