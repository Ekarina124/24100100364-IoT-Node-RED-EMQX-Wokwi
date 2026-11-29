/*
  CHALLENGE Pertemuan 10 - LEVEL 1 (Dasar)
  Sistem Kontrol Jarak Jauh: Node-RED + EMQX + Wokwi (ESP32)
  NIM : 2410010364

  - Baca DHT22 (GPIO 15), publish suhu tiap 5 detik
  - Subscribe perintah LED (ON/OFF) -> LED di GPIO 2
  - Publish status LED sebagai feedback
*/
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define NIM "2410010364"

// ================= KONFIGURASI =================
const char* WIFI_SSID   = "Wokwi-GUEST";
const char* WIFI_PASS   = "";
const char* MQTT_SERVER = "broker.emqx.io";
const int   MQTT_PORT   = 1883;

const char* TOPIC_SUHU       = "iot/" NIM "/sensor/suhu";
const char* TOPIC_LED        = "iot/" NIM "/aktuator/led";
const char* TOPIC_STATUS_LED = "iot/" NIM "/status/led";

#define DHT_PIN  15
#define DHT_TYPE DHT22
#define LED_PIN  2

const unsigned long INTERVAL_PUBLISH = 5000;  // 5 detik

// ================= OBJEK & STATE =================
WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHT_PIN, DHT_TYPE);

String ledState = "OFF";
unsigned long lastPublish = 0;

// ================= WIFI =================
void setupWifi() {
  Serial.print("[WiFi] Menghubungkan ke ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("[WiFi] Terhubung, IP: ");
  Serial.println(WiFi.localIP());
}

// ================= FEEDBACK STATUS =================
void publishStatusLed() {
  client.publish(TOPIC_STATUS_LED, ledState.c_str());
  Serial.print("[MQTT] Publish status LED -> ");
  Serial.println(ledState);
}

// ================= CALLBACK MQTT =================
void callback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  message.trim();
  message.toUpperCase();

  Serial.print("[MQTT] Pesan masuk [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(message);

  if (String(topic) == TOPIC_LED) {
    if (message == "ON" || message == "1") {
      ledState = "ON";
      digitalWrite(LED_PIN, HIGH);
      Serial.println("[AKTUATOR] LED (GPIO 2) MENYALA");
    } else if (message == "OFF" || message == "0") {
      ledState = "OFF";
      digitalWrite(LED_PIN, LOW);
      Serial.println("[AKTUATOR] LED (GPIO 2) MATI");
    } else {
      Serial.println("[AKTUATOR] Perintah LED tidak dikenal");
      return;
    }
    publishStatusLed();  // feedback ke dashboard
  }
}

// ================= RECONNECT MQTT =================
void reconnect() {
  while (!client.connected()) {
    String clientId = "ESP32-" NIM "-" + String(random(0xffff), HEX);
    Serial.print("[MQTT] Menghubungkan ke broker...");
    if (client.connect(clientId.c_str())) {
      Serial.println(" terhubung");
      client.subscribe(TOPIC_LED);
      Serial.print("[MQTT] Subscribe: ");
      Serial.println(TOPIC_LED);
      publishStatusLed();
    } else {
      Serial.print(" gagal, rc=");
      Serial.print(client.state());
      Serial.println(" coba lagi 3 detik");
      delay(3000);
    }
  }
}

// ================= SETUP & LOOP =================
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  dht.begin();

  setupWifi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  unsigned long now = millis();
  if (now - lastPublish >= INTERVAL_PUBLISH) {
    lastPublish = now;
    float t = dht.readTemperature();
    if (isnan(t)) {
      Serial.println("[SENSOR] Gagal membaca DHT22");
      return;
    }
    client.publish(TOPIC_SUHU, String(t, 1).c_str());
    Serial.print("[SENSOR] Publish suhu -> ");
    Serial.print(t, 1);
    Serial.println(" C");
  }
}
