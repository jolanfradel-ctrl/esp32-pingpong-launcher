#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "Step.h"

#include "mqttWifi.h"
#include "OtaManager.h"
#include <ESP32Servo.h>
#include <esp_task_wdt.h>


enum CmdType { CMD_ESC, CMD_STEP };
enum Vitesse { VIT_MIN, VIT_MIDDLE, VIT_MAX };
enum Effet   { EFFET_NEUTRE, EFFET_TOPSPIN, EFFET_BACKSPIN };

struct MotorCmd {
  CmdType type;
  uint8_t id;      // 1 ou 2
  int32_t value;   // µs pour l'ESC, position pour le stepper
};

QueueHandle_t motorQueue;

struct ShotCmd {
  uint8_t zone;      // 1 à 9
  Vitesse vitesse;
  Effet   effet;
};

QueueHandle_t shotQueue;

struct ShotParams {
  int32_t pan;    // orientation (position stepper)
  int32_t tilt;   // inclinaison (position stepper)
  int16_t esc1;   // µs
  int16_t esc2;   // µs
};

const ShotParams tableTir[] = TABLE_TIR;
static_assert(sizeof(tableTir) / sizeof(tableTir[0]) == 81, "TABLE_TIR doit contenir 81 lignes");

const ShotParams& chercherTir(const ShotCmd& s) {
  return tableTir[((s.zone - 1) * 3 + s.vitesse) * 3 + s.effet];
}



static const char* NOMS_VITESSE[] = { "min", "middle", "max" };
static const char* NOMS_EFFET[]   = { "neutre", "topspin", "backspin" };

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

volatile bool stopMotors    = false;   // demandé par l'OTA
volatile bool motorsStopped = false;   // confirmé par TaskMotors

volatile bool mqttOk = false;   // mis à jour par TaskCore0, lu par TaskMotors

// ==== Objets pilotés ====
Servo monESC1;
Servo monESC2;

Step monStep1(Motor1_STEP_PIN, Motor1_DIR_PIN);
Step monStep2(Motor2_STEP_PIN, Motor2_DIR_PIN);



// ==== Handlers MQTT ====
void Handle_Esc(void* obj, const String& msg) {
  MotorCmd c{CMD_ESC, (uint8_t)(obj == &monESC1 ? 1 : 2), (int32_t)constrain(msg.toInt(), 1000, 2000)};
  xQueueSend(motorQueue, &c, 0);   // 0 = ne bloque jamais
}

void Handle_Step(void* obj, const String& msg) {
  MotorCmd c{CMD_STEP, (uint8_t)(obj == &monStep1 ? 1 : 2), (int32_t)msg.toInt()};
  xQueueSend(motorQueue, &c, 0);
}

void Handle_OTA(void* obj, const String& msg) {
  (void)obj;          // inutilisé, évite un warning
  otaUrl = msg;
  otaPending = true;  // le flag en dernier, une fois l'URL écrite
}

// Format attendu : "zone,vitesse,effet"  ex : "5,max,topspin"
void Handle_Shot(void* obj, const String& msg) {
  (void)obj;

  int p1 = msg.indexOf(',');
  int p2 = msg.indexOf(',', p1 + 1);
  if (p1 < 0 || p2 < 0) {
    Serial.printf("[SHOT] format invalide : %s\n", msg.c_str());
    return;
  }

  int zone = msg.substring(0, p1).toInt();
  String vit = msg.substring(p1 + 1, p2);  vit.trim(); vit.toLowerCase();
  String eff = msg.substring(p2 + 1);      eff.trim(); eff.toLowerCase();

  ShotCmd s;

  if (zone < 1 || zone > 9) {
    Serial.printf("[SHOT] zone invalide : %d\n", zone);
    return;
  }
  s.zone = (uint8_t)zone;

  if      (vit == "min")    s.vitesse = VIT_MIN;
  else if (vit == "middle") s.vitesse = VIT_MIDDLE;
  else if (vit == "max")    s.vitesse = VIT_MAX;
  else { Serial.printf("[SHOT] vitesse invalide : %s\n", vit.c_str()); return; }

  if      (eff == "neutre")   s.effet = EFFET_NEUTRE;
  else if (eff == "topspin")  s.effet = EFFET_TOPSPIN;
  else if (eff == "backspin") s.effet = EFFET_BACKSPIN;
  else { Serial.printf("[SHOT] effet invalide : %s\n", eff.c_str()); return; }

  if (xQueueSend(shotQueue, &s, 0) != pdTRUE) {
    Serial.println("[SHOT] file pleine, commande ignoree");
  }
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
  unsigned long lastAlive = 0;
  for (;;) {
    if (!otaRunning) {
      mqttWifiLoop();
       mqttOk = mqttWifiConnected();
      if (millis() - lastAlive >= 1000) {
        lastAlive = millis();
        mqttWifiPublish("esp32/status", "alive");
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ==== Tâche OTA ====
void TaskOta(void* parameter) {
  for (;;) {
    if (otaPending) {
      otaPending = false;
      otaRunning = true;                 // TaskCore0 arrête mqttWifiLoop()
      stopMotors = true;
      while (!motorsStopped) vTaskDelay(pdMS_TO_TICKS(10)); // Attention sa peut blocker ici
      vTaskDelay(pdMS_TO_TICKS(1500));   // laisse TaskCore0 finir son tour en cours
      mqttWifiStop();                    // coupe MQTT, libère la RAM
      Serial.println("[OTA] MQTT coupe, lancement...");
      otaUpdateFromUrl(otaUrl);          // reboot si succès

      // Si on arrive ici = échec : on relance MQTT
      Serial.println("[OTA] Echec, relance MQTT...");
      initMqtt();
      stopMotors = false;
      motorsStopped = false;
      otaRunning = false;                // TaskCore0 reprend mqttWifiLoop()
    }
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

void TaskMotors(void*) {
  esp_task_wdt_add(NULL);
  MotorCmd c;
  unsigned long lastOk = millis();
  bool failsafe = false;

  for (;;) {
    esp_task_wdt_reset();
    if (stopMotors) {
      if (!motorsStopped) {
        monESC1.writeMicroseconds(1000);
        monESC2.writeMicroseconds(1000);
        xQueueReset(motorQueue);
        // arrêter les steppers ici
        motorsStopped = true;
      }
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    if (mqttOk) {
      lastOk = millis();
      failsafe = false;
    } else if (!failsafe && millis() - lastOk > 2000) {
      monESC1.writeMicroseconds(1000);
      monESC2.writeMicroseconds(1000);
      xQueueReset(motorQueue);
      failsafe = true;
      Serial.println("[FAILSAFE] connexion perdue, ESC a 1000");
    }

    // --- Commandes normales ---
    while (xQueueReceive(motorQueue, &c, pdMS_TO_TICKS(10)) == pdTRUE) {
      if (failsafe) continue;   // ignore tant que la connexion n'est pas revenue
      Serial.printf("[Core %d] %s %d = %ld\n", xPortGetCoreID(),
      c.type == CMD_ESC ? "ESC" : "STEP", c.id, (long)c.value);
      if (c.type == CMD_ESC) (c.id == 1 ? monESC1 : monESC2).writeMicroseconds(c.value);
      else                   (c.id == 1 ? monStep1 : monStep2).commander(c.value, 200);
    }
  }
}

void TaskPlanner(void*) {
  ShotCmd s;
  for (;;) {
    if (xQueueReceive(shotQueue, &s, portMAX_DELAY) == pdTRUE) {
      const ShotParams& p = chercherTir(s);
      Serial.printf("[Core %d] TIR zone=%d vitesse=%s effet=%s -> pan=%ld tilt=%ld esc1=%d esc2=%d\n",
              xPortGetCoreID(), s.zone, NOMS_VITESSE[s.vitesse], NOMS_EFFET[s.effet],
              (long)p.pan, (long)p.tilt, p.esc1, p.esc2);
    }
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

  monESC2.attach(PIN_ESC2, 1000, 2000);
  monESC2.writeMicroseconds(1000);

  int ch = monESC1.attach(PIN_ESC1, 1000, 2000);
  Serial.printf("attach = %d\n", ch);   // 0 = échec
  delay(1500);

  // --- Steppers : init + homing ---
  monStep1.begin();
  monStep2.begin();
  if (!monStep1.initialiser(PIN_FC1, LOW, 5000)) Serial.println("[HOMING] step1 echec");
  if (!monStep2.initialiser(PIN_FC2, LOW, 5000)) Serial.println("[HOMING] step2 echec");

  motorQueue = xQueueCreate(16, sizeof(MotorCmd));
  shotQueue  = xQueueCreate(4,  sizeof(ShotCmd));

  // Wi-Fi + MQTT
  connectWiFi();
  initMqtt();

  delay(1500);  // laisse les ESC s'armer

  xTaskCreatePinnedToCore(TaskCore0Code, "TaskCore0", 10000, NULL, 2, &TaskCore0, 0);
  xTaskCreatePinnedToCore(TaskOta, "TaskOta", 16384, NULL, 1, NULL, 0);

  delay(500);

  xTaskCreatePinnedToCore(TaskMotors, "TaskMotors", 10000, NULL, 3, &TaskCore1, 1);
  xTaskCreatePinnedToCore(TaskPlanner, "TaskPlanner", 4096, NULL, 2, NULL, 1);

  printf("Tâches créées sur les cores 0 et 1.\n");
  printf("temps = %lu ms\n", millis());
  printf("version firmware = %s\n", FIRMWARE_VERSION);
}
  

void loop() {
  // Tout est géré par les tâches
}