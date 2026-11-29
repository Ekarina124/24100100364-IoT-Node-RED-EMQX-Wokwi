/*
  CHALLENGE Pertemuan 10 - LEVEL 2 (Menengah)
  Tambahan dari Level 1: kontrol PWM (kecerahan LED) + alarm suhu > 35 C
  NIM : 2410010364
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
const char* TOPIC_PWM        = "iot/" NIM "/aktuator/pwm";
const char* TOPIC_ALARM      = "iot/" NIM "/alarm/suhu";

#define DHT_PIN  15
#define DHT_TYPE DHT22
#define LED_PIN  2

#define BATAS_SUHU 35.0
#define PWM_FREQ   5000
#define PWM_RES    8      // 8 bit -> 0-255

const unsigned long INTERVAL_PUBLISH = 5000;  // 5 detik

// ================= OBJEK & STATE =================
WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHT_PIN, DHT_TYPE);

String ledState = "OFF";
int pwmValue = 255;           // kecerahan terakhir (0-255)
bool alarmActive = false;
unsigned long lastPublish = 0;

// ================= PWM (kompatibel core ESP32 2.x dan 3.x) =================
void setupPwm() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(LED_PIN, PWM_FREQ, PWM_RES);
#else
  ledcSetup(0, PWM_FREQ, PWM_RES);
  ledcAttachPin(LED_PIN, 0);
#endif
}

void writePwm(int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LED_PIN, duty);
#else
  ledcWrite(0, duty);
#endif
}

void applyLed() {
  int duty = (ledState == "ON") ? pwmValue : 0;
  writePwm(duty);
}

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

  String t = String(topic);

  if (t == TOPIC_LED) {
    if (message == "ON" || message == "1") {
      ledState = "ON";
      if (pwmValue == 0) pwmValue = 255;
      Serial.println("[AKTUATOR] LED (GPIO 2) MENYALA");
    } else if (message == "OFF" || message == "0") {
      ledState = "OFF";
      Serial.println("[AKTUATOR] LED (GPIO 2) MATI");
    } else {
      Serial.println("[AKTUATOR] Perintah LED tidak dikenal");
      return;
    }
    applyLed();
    publishStatusLed();

  } else if (t == TOPIC_PWM) {
    int val = constrain(message.toInt(), 0, 255);
    pwmValue = val;
    ledState = (val > 0) ? "ON" : "OFF";
    applyLed();
    Serial.print("[AKTUATOR] LED PWM (GPIO 2) -> ");
    Serial.print(val);
    Serial.print("/255 (");
    Serial.print(val * 100 / 255);
    Serial.println("%)");
    publishStatusLed();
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
      client.subscribe(TOPIC_PWM);
      Serial.println("[MQTT] Subscribe: LED dan PWM");
      publishStatusLed();
    } else {
      Serial.print(" gagal, rc=");
      Serial.print(client.state());
      Serial.println(" coba lagi 3 detik");
      delay(3000);
    }
  }
}

// ================= SENSOR + ALARM =================
void bacaDanKirimSuhu() {
  float t = dht.readTemperature();
  if (isnan(t)) {
    Serial.println("[SENSOR] Gagal membaca DHT22");
    return;
  }
  client.publish(TOPIC_SUHU, String(t, 1).c_str());
  Serial.print("[SENSOR] Publish suhu -> ");
  Serial.print(t, 1);
  Serial.println(" C");

  if (t > BATAS_SUHU) {
    client.publish(TOPIC_ALARM, "ALARM");
    alarmActive = true;
    Serial.println("[ALARM] Suhu > 35 C, publish ALARM");
  } else if (alarmActive) {
    client.publish(TOPIC_ALARM, "NORMAL");
    alarmActive = false;
    Serial.println("[ALARM] Suhu kembali normal, publish NORMAL");
  }
}

// ================= SETUP & LOOP =================
void setup() {
  Serial.begin(115200);
  setupPwm();
  writePwm(0);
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
    bacaDanKirimSuhu();
  }
}
