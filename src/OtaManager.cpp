#include "OtaManager.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>

bool otaUpdateFromUrl(const String& url) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[OTA] Pas de Wi-Fi, annulation.");
        return false;
    }

    Serial.print("[OTA] Telechargement depuis : ");
    Serial.println(url);
    Serial.printf("[OTA] RAM libre: %u | RSSI: %d dBm\n", ESP.getFreeHeap(), WiFi.RSSI());

    WiFiClientSecure secureClient;
    WiFi.setSleep(false);   // coupe le mode économie d'énergie Wi-Fi, plus stable
    secureClient.setInsecure();           // a remplacer par setCACert() en prod
    secureClient.setTimeout(20);          // en secondes

    HTTPClient http;
    http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
    http.setTimeout(20000);               // en ms
    http.setConnectTimeout(20000);
    http.setReuse(false);
    http.setUserAgent("ESP32-OTA");

    bool isHttps = url.startsWith("https://");
    bool beginOk = isHttps ? http.begin(secureClient, url) : http.begin(url);

    if (!beginOk) {
        Serial.println("[OTA] Echec http.begin()");
        return false;
    }

    int httpCode = http.GET();
    Serial.printf("[OTA] Code HTTP: %d | RAM libre: %u\n", httpCode, ESP.getFreeHeap());
    if (httpCode != HTTP_CODE_OK) {
        Serial.printf("[OTA] Echec HTTP, code=%d (%s)\n", httpCode, http.errorToString(httpCode).c_str());
        http.end();
        return false;
    }

    int contentLength = http.getSize();
    if (contentLength <= 0) {
        Serial.println("[OTA] Content-Length invalide.");
        http.end();
        return false;
    }

    if (!Update.begin(contentLength)) {
        Serial.printf("[OTA] Update.begin() echec : %s\n", Update.errorString());
        http.end();
        return false;
    }

    Serial.println("[OTA] Ecriture du firmware...");
    WiFiClient* stream = http.getStreamPtr();
    uint8_t buf[1024];
    size_t written = 0;
    unsigned long lastData = millis();
    int lastPercent = -1;

    while (written < (size_t)contentLength) {
        size_t avail = stream->available();
        if (avail) {
            int n = stream->readBytes(buf, min(avail, (size_t)sizeof(buf)));
            if (Update.write(buf, n) != (size_t)n) {
                Serial.println("[OTA] Erreur d'ecriture flash");
                Update.abort();
                http.end();
                return false;
            }
            written += n;
            lastData = millis();

            int percent = (int)((uint64_t)written * 100 / contentLength);
            if (percent != lastPercent && percent % 5 == 0) {
                Serial.printf("[OTA] %d%%\n", percent);
                lastPercent = percent;
            }
        } else if (millis() - lastData > 50000) {
            Serial.println("[OTA] Timeout reception");
            Update.abort();
            http.end();
            return false;
        }
        delay(1);   // laisse IDLE0/IDLE1 nourrir le watchdog
    }

    if (written != (size_t)contentLength) {
        Serial.printf("[OTA] Ecrit %u / %d octets seulement\n", (unsigned)written, contentLength);
        Update.abort();
        http.end();
        return false;
    }

    if (!Update.end()) {
        Serial.printf("[OTA] Update.end() echec : %s\n", Update.errorString());
        http.end();
        return false;
    }

    if (!Update.isFinished()) {
        Serial.println("[OTA] Mise a jour non terminee.");
        http.end();
        return false;
    }

    Serial.println("[OTA] Succes ! Redemarrage...");
    http.end();
    delay(500);
    ESP.restart();
    return true; // jamais atteint (restart avant)
}