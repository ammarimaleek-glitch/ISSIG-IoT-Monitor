#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ── Config ──────────────────────────────────────────
const char* ssid        = "malek";
const char* password    = "01052015";
const char* mqtt_server = "10.235.230.172";
const int   mqtt_port   = 1883;
const char* mqtt_topic  = "labo/node1";

// ── Pins capteurs ───────────────────────────────────
#define MQ2_PIN       34   // Analog
#define FLAME_PIN     23   // Digital

// ── Pins actionneurs ────────────────────────────────
#define LED_PIN        5   // LED rouge
#define BUZZER_PIN     4   // Buzzer
#define RELAY_PIN     26   // Relay → ventilateur

// ── Seuil gaz ───────────────────────────────────────
#define GAS_THRESHOLD 250

WiFiClient   espClient;
PubSubClient client(espClient);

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
    if (client.connect("ESP32_Node1")) {
      Serial.println("MQTT connected");
    } else {
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  // ── Force tous les actionneurs OFF au démarrage ──
  pinMode(LED_PIN,    OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RELAY_PIN,  OUTPUT);
  digitalWrite(LED_PIN,    LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(RELAY_PIN,  LOW);  // ← important : force LOW avant WiFi

  pinMode(FLAME_PIN, INPUT);

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) reconnect_mqtt();
  client.loop();

  // ── Lecture gaz (moyenne 10 lectures) ───────────
  long total = 0;
  for (int i = 0; i < 10; i++) {
    total += analogRead(MQ2_PIN);
    delay(10);
  }
  float gas_ppm = total / 10.0;

  // ── Lecture flamme ───────────────────────────────
  bool flame = (digitalRead(FLAME_PIN) == HIGH); // HIGH = flamme

  // ── Logique actionneurs ──────────────────────────
  // Flamme → LED + Buzzer
  digitalWrite(LED_PIN,    flame ? HIGH : LOW);
  digitalWrite(BUZZER_PIN, flame ? HIGH : LOW);

  // Gaz → Relay (ventilateur)
  digitalWrite(RELAY_PIN, (gas_ppm > GAS_THRESHOLD) ? HIGH : LOW);

  // ── Build JSON ───────────────────────────────────
  StaticJsonDocument<128> doc;
  doc["gas"]         = gas_ppm;
  doc["flame"]       = flame;
  doc["flame_alert"] = flame;
  doc["gas_alert"]   = (gas_ppm > GAS_THRESHOLD);

  char payload[128];
  serializeJson(doc, payload);

  client.publish(mqtt_topic, payload);
  Serial.println("Published: " + String(payload));

  delay(500);
}




