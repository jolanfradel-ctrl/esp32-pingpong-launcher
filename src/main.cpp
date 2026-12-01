#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "Step.h"

#include "mqttWifi.h"
#include "OtaManager.h"
#include <ESP32Servo.h>

// ==== Type d'une ligne de la table MQTT ====
struct MqttRoute {
  const char* topic;
  void* obj;
  void (*handler)(void*, const String&);
};

// ==== Handles des tâches ====
TaskHandle_t TaskCore0;
TaskHandle_t TaskCore1;

// ==== Variables globales ====
volatile bool otaPending = false;
volatile bool otaRunning = false;
String otaUrl;

// ==== Objets pilotés ====
Servo monESC1;
Servo monESC2;

Step monStep1(Motor1_STEP_PIN, Motor1_DIR_PIN);
Step monStep2(Motor2_STEP_PIN, Motor2_DIR_PIN);

// ==== Handlers MQTT ====
void Handle_Esc(void* obj, const String& msg) {
  Servo* esc = static_cast<Servo*>(obj);          // on retrouve le vrai type
  int pwm = constrain(msg.toInt(), 1000, 2000);   // sécurité : jamais hors plage
  esc->writeMicroseconds(pwm);
  Serial.printf("PWM envoyé : %d\n", pwm);
}

void Handle_Step(void* obj, const String& msg) {
  Step* stepper = static_cast<Step*>(obj);        // on retrouve le vrai type
  int position = msg.toInt();
  stepper->commander(position, 200);
  Serial.printf("Commande Stepper : position=%d\n", position);
}

void Handle_OTA(void* obj, const String& msg) {
  (void)obj;          // inutilisé, évite un warning
  otaUrl = msg;
  otaPending = true;  // le flag en dernier, une fois l'URL écrite
}

// ==== Table de routage (définie dans config.h) ====
// Doit venir APRÈS les objets et les handlers
const MqttRoute routes[] = TABLE_MQTT_HANDLE;

// ==== Callback appelé à chaque message MQTT reçu ====
void onMqttMessage(const char* topic, const byte* payload, unsigned int length) {
  String msg;
  msg.reserve(length);
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];

  for (const MqttRoute& r : routes) {
    if (strcmp(topic, r.topic) == 0) {
      r.handler(r.obj, msg);
      return;
    }
  }
  Serial.printf("[UNKNOWN] topic=%s msg=%s\n", topic, msg.c_str());
}

// ==== Init MQTT (réutilisée après un OTA raté) ====
void initMqtt() {
  constexpr size_t N = sizeof(routes) / sizeof(routes[0]);
  static const char* topics[N];   // static : le pointeur doit rester valide
  for (size_t i = 0; i < N; i++) topics[i] = routes[i].topic;
  mqttWifiInit(mqtt_server, 8883, mqtt_user, mqtt_pass, topics, N, onMqttMessage);
}

// ==== Tâche exécutée sur le Core 0 ====
void TaskCore0Code(void* parameter) {
  for (;;) {
    if (!otaRunning) {
      mqttWifiLoop();
      mqttWifiPublish("esp32/status", "alive");
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

// ==== Tâche OTA ====
void TaskOta(void* parameter) {
  for (;;) {
    if (otaPending) {
      otaPending = false;
      otaRunning = true;                 // TaskCore0 arrête mqttWifiLoop()
      vTaskDelay(pdMS_TO_TICKS(1500));   // laisse TaskCore0 finir son tour en cours
      mqttWifiStop();                    // coupe MQTT, libère la RAM
      Serial.println("[OTA] MQTT coupe, lancement...");
      otaUpdateFromUrl(otaUrl);          // reboot si succès

      // Si on arrive ici = échec : on relance MQTT
      Serial.println("[OTA] Echec, relance MQTT...");
      initMqtt();
      otaRunning = false;                // TaskCore0 reprend mqttWifiLoop()
    }
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

// ==== Tâche exécutée sur le Core 1 ====
void TaskCore1Code(void* parameter) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

void connectWiFi() {
  Serial.print("Connexion au Wi-Fi");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("Connecté ! Adresse IP : ");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  vTaskDelay(pdMS_TO_TICKS(1000));

  // Moteurs à l'arrêt AVANT tout le reste
  monESC1.attach(PIN_ESC1, 1000, 2000);
  monESC2.attach(PIN_ESC2, 1000, 2000);
  monESC1.writeMicroseconds(1000);
  monESC2.writeMicroseconds(1000);

  // Wi-Fi + MQTT
  connectWiFi();
  initMqtt();

  delay(1500);  // laisse les ESC s'armer

  //Tache sur coeur 0 MQTT + OTA + WIFI 
  xTaskCreatePinnedToCore(TaskCore0Code, "TaskCore0", 10000, NULL, 1, &TaskCore0, 0);
  xTaskCreatePinnedToCore(TaskOta, "TaskOta", 16384, NULL, 1, NULL, 0);

  delay(500);

  //Tache sur coeur 1 pour le reste (Control moteur en temps réel) 
  xTaskCreatePinnedToCore(TaskCore1Code, "TaskCore1", 10000, NULL, 1, &TaskCore1, 1);

  printf("Tâches créées sur les cores 0 et 1.\n");
  printf("temps = %lu ms\n", millis());
  printf("version firmware = %s\n", FIRMWARE_VERSION);
}

void loop() {
  // Tout est géré par les tâches
}