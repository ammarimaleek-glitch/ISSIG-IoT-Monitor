#include <Arduino.h>
#include <DHTesp.h>
#include <LoRa.h>
#include <SPI.h>

// ============================================================
// PINS CAPTEURS
// ============================================================
#define DHTPIN        22    // DHT11 data pin
#define FLAME_PIN     36    // Flame sensor AO
#define MQ2_PIN       39    // MQ-2 gaz AO
#define LDR_PIN       2     // LDR lumiere AO
#define SOUND_PIN     0     // Sound sensor AO

// ============================================================
// LORA PINS — Heltec Wireless Stick
// ============================================================
#define LORA_SCK      5
#define LORA_MISO     19
#define LORA_MOSI     27
#define LORA_SS       18
#define LORA_RST      14
#define LORA_DIO0     26

// ============================================================
// PARAMETRES LORA
// ============================================================
#define LORA_FREQ     868E6
#define LORA_SF       7
#define LORA_BW       125E3
#define LORA_CR       5
#define SEND_INTERVAL 5000

DHTesp dht;
unsigned long lastSend = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial);

  // Initialiser DHTesp
  dht.setup(DHTPIN, DHTesp::DHT11);
  delay(3000);  // DHT11 y7taj warm-up

  // Test lecture direct
  TempAndHumidity test = dht.getTempAndHumidity();
  Serial.printf("DHT Test — Temp: %.1f  Hum: %.1f\n", test.temperature, test.humidity);

  pinMode(FLAME_PIN, INPUT);
  pinMode(MQ7_PIN,   INPUT);
  pinMode(LDR_PIN,   INPUT);
  pinMode(SOUND_PIN, INPUT);

  // Initialiser LoRa
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_SS);
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQ)) {
    Serial.println("LoRa FAIL — verifier wiring");
    while (1);
  }

  LoRa.setSpreadingFactor(LORA_SF);
  LoRa.setSignalBandwidth(LORA_BW);
  LoRa.setCodingRate4(LORA_CR);
  LoRa.enableCrc();

  Serial.println("LoRa OK — 868 MHz");
}

void loop() {
  unsigned long now = millis();

  if (now - lastSend >= SEND_INTERVAL) {
    lastSend = now;

    // --- Lire DHT11 ---
    TempAndHumidity data = dht.getTempAndHumidity();
    float temperature = data.temperature;
    float humidity    = data.humidity;

    // Verifier si lecture valide
    if (isnan(temperature) || isnan(humidity)) {
      temperature = -1;
      humidity    = -1;
    }

    // --- Lire capteurs analogiques ---
    int flame = analogRead(FLAME_PIN);
    int gaz   = analogRead(MQ7_PIN);
    int ldr   = analogRead(LDR_PIN);
    int sound = analogRead(SOUND_PIN);

    // --- Afficher Serial ---
    Serial.printf("Temp: %.1f  Hum: %.1f  Flame: %d  Gaz: %d  LDR: %d  Sound: %d\n",
                  temperature, humidity, flame, gaz, ldr, sound);

    // --- Construire JSON ---
    String json = "{";
    json += "\"t\":"  + String(temperature, 1) + ",";
    json += "\"h\":"  + String(humidity, 1)    + ",";
    json += "\"f\":"  + String(flame)           + ",";
    json += "\"g\":"  + String(gaz)             + ",";
    json += "\"l\":"  + String(ldr)             + ",";
    json += "\"s\":"  + String(sound);
    json += "}";

    // --- Envoyer via LoRa ---
    LoRa.beginPacket();
    LoRa.print(json);
    LoRa.endPacket();

    Serial.println("LoRa envoye: " + json);
  }
}