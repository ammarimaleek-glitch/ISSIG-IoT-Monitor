#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

// ── Config ──────────────────────────────────────────
const char* ssid        = "malek";
const char* password    = "01052015";
const char* mqtt_server = "10.235.230.172";
const int   mqtt_port   = 1883;
const char* mqtt_topic  = "labo/node2";   // ← même topic qu'avant

// ── Pins capteurs ───────────────────────────────────
#define DHT_PIN   4
#define DHT_TYPE  DHT11

// ── Pins actionneurs ────────────────────────────────
#define LED_GREEN  19   // Temp < 20°C  → froid
#define LED_YELLOW 18   // 20 ≤ T < 30  → normal
#define LED_RED     5   // Temp ≥ 30°C  → chaud

// ── Seuils température ──────────────────────────────
#define TEMP_LOW  20.0
#define TEMP_HIGH 30.0

DHT          dht(DHT_PIN, DHT_TYPE);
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
    if (client.connect("ESP32_Node2")) {
      Serial.println("MQTT connected");
    } else {
      delay(2000);
    }
  }
}

// Allume une seule LED, éteint les autres
void setLeds(bool g, bool y, bool r) {
  digitalWrite(LED_GREEN,  g ? HIGH : LOW);
  digitalWrite(LED_YELLOW, y ? HIGH : LOW);
  digitalWrite(LED_RED,    r ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
   dht.begin();

  // Actionneurs
  pinMode(LED_GREEN,  OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_RED,    OUTPUT);
  setLeds(false, false, false);

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) reconnect_mqtt();
  client.loop();

  // ── Lecture DHT11 ───────────────────────────────────
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();
   if (isnan(temp) || isnan(hum)) {
    Serial.println("DHT11 read error!");
    delay(2000);
    return;
  }

  // ── Logique LEDs ────────────────────────────────────
  String clim_state;
  if (temp < TEMP_LOW) {
    setLeds(true, false, false);  // verte
    clim_state = "OFF";
  } else if (temp < TEMP_HIGH) {
    setLeds(false, true, false);  // jaune
    clim_state = "STANDBY";
  } else {
    setLeds(false, false, true);  // rouge
    clim_state = "ON";
  }
  // ── Build JSON ──────────────────────────────────────
  StaticJsonDocument<128> doc;
  doc["temperature"] = temp;
  doc["humidity"]    = hum;
  doc["clim_state"]  = clim_state;   // ← ajouté

  char payload[128];
  serializeJson(doc, payload);

  client.publish(mqtt_topic, payload);
  Serial.println("Published: " + String(payload));

  delay(5000);
}
