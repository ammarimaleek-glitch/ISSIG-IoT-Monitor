#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ── Config ──────────────────────────────────────────
const char* ssid        = "malek";
const char* password    = "01052015";
const char* mqtt_server = "10.235.230.172";
const int   mqtt_port   = 1883;
const char* mqtt_topic  = "labo/node3";   // ← même topic qu'avant

// ── Pins capteurs ───────────────────────────────────
#define PIR_PIN    23    // Digital
#define LDR_PIN    32   // Analog
#define SOUND_PIN  33   // Analog

// ── Pins actionneurs ────────────────────────────────
#define BUZZER_PIN  5   // Buzzer
// ── Seuils ──────────────────────────────────────────
#define LDR_THRESHOLD   500   // en dessous = nuit/sombre
#define SOUND_THRESHOLD 700   // au dessus  = son fort

WiFiClient   espClient;
PubSubClient client(espClient);

// Variables buzzer non-bloquant
unsigned long buzzerTimer    = 0;
bool          buzzerActive   = false;
const long    BUZZER_DURATION = 3000; // 3 secondes

void setup_wifi() {
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi: " + WiFi.localIP().toString());
  }

void reconnect_mqtt() {
  while (!client.connected()) {
    if (client.connect("ESP32_Node3")) {
      Serial.println("MQTT connected");
    } else {
      delay(2000);
    }
  }
}

void triggerBuzzer() {
  if (!buzzerActive) {
    digitalWrite(BUZZER_PIN, HIGH);
    buzzerActive = true;
    buzzerTimer  = millis();
  }
}
void setup() {
  Serial.begin(115200);

  // Capteurs
  pinMode(PIR_PIN, INPUT);

  // Actionneurs
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
   if (!client.connected()) reconnect_mqtt();
  client.loop();

  // ── Auto-stop buzzer après 3s ────────────────────
  if (buzzerActive && (millis() - buzzerTimer > BUZZER_DURATION)) {
    digitalWrite(BUZZER_PIN, LOW);
    buzzerActive = false;
  }

  // ── Lecture capteurs ────────────────────────────────
  bool  motion = (digitalRead(PIR_PIN) == HIGH);
  int   ldr    = analogRead(LDR_PIN);
  float light  = map(ldr, 0, 4095, 0, 1000);
  int   snd    = analogRead(SOUND_PIN);
  float sound  = map(snd, 0, 4095, 30, 120);

  bool isNight = (ldr < LDR_THRESHOLD);
  bool isLoud  = (snd > SOUND_THRESHOLD);
 // ── Logique buzzer ──────────────────────────────────
  if (isLoud)            triggerBuzzer(); // son fort
  if (motion && isNight) triggerBuzzer(); // mouvement + nuit

  // ── Build JSON ──────────────────────────────────────
  StaticJsonDocument<128> doc;
  doc["motion"] = motion;
  doc["light"]  = light;
  doc["sound"]  = sound;

  char payload[128];
  serializeJson(doc, payload);

  client.publish(mqtt_topic, payload);
  Serial.println("Published: " + String(payload));

  delay(5000);
}
