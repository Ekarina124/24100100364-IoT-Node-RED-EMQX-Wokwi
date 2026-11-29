/*
  CHALLENGE Pertemuan 10 - LEVEL 3 (Lanjutan / Bonus)
  Multi-aktuator + mode AUTO/MANUAL
  NIM : 2410010364

  Pin: DHT22=15, LED=2, Buzzer=4, Servo=13
  AUTO   : suhu > 35 C -> buzzer ON + servo 90 derajat, selain itu buzzer OFF + servo 0
  MANUAL : buzzer dan servo dikontrol penuh dari dashboard
*/
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ESP32Servo.h>

#define NIM "2410010364"

// ================= KONFIGURASI =================
const char* WIFI_SSID   = "Wokwi-GUEST";
const char* WIFI_PASS   = "";
const char* MQTT_SERVER = "broker.emqx.io";
const int   MQTT_PORT   = 1883;

const char* TOPIC_SUHU          = "iot/" NIM "/sensor/suhu";
const char* TOPIC_LED           = "iot/" NIM "/aktuator/led";
const char* TOPIC_STATUS_LED    = "iot/" NIM "/status/led";
const char* TOPIC_PWM           = "iot/" NIM "/aktuator/pwm";
const char* TOPIC_ALARM         = "iot/" NIM "/alarm/suhu";
const char* TOPIC_MODE          = "iot/" NIM "/mode";
const char* TOPIC_BUZZER        = "iot/" NIM "/aktuator/buzzer";
const char* TOPIC_SERVO         = "iot/" NIM "/aktuator/servo";
const char* TOPIC_STATUS_MODE   = "iot/" NIM "/status/mode";
const char* TOPIC_STATUS_BUZZER = "iot/" NIM "/status/buzzer";
const char* TOPIC_STATUS_SERVO  = "iot/" NIM "/status/servo";

#define DHT_PIN    15
#define DHT_TYPE   DHT22
#define LED_PIN    2
#define BUZZER_PIN 4
#define SERVO_PIN  13

#define BATAS_SUHU 35.0
#define PWM_FREQ   5000
#define PWM_RES    8

const unsigned long INTERVAL_PUBLISH = 5000;  // 5 detik

// ================= OBJEK & STATE =================
WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHT_PIN, DHT_TYPE);
Servo servo;

String ledState = "OFF";
int pwmValue = 255;
String mode = "MANUAL";
String buzzerState = "OFF";
int servoAngle = 0;
bool alarmActive = false;
float lastTemp = NAN;
unsigned long lastPublish = 0;

// ================= PWM LED (kompatibel core ESP32 2.x dan 3.x) =================
void setupPwm() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(LED_PIN, PWM_FREQ, PWM_RES);
#else
  ledcSetup(4, PWM_FREQ, PWM_RES);
  ledcAttachPin(LED_PIN, 4);
#endif
}

void writePwm(int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LED_PIN, duty);
#else
  ledcWrite(4, duty);
#endif
}

void applyLed() {
  writePwm((ledState == "ON") ? pwmValue : 0);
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
  Serial.print("[MQTT] Status LED -> ");
  Serial.println(ledState);
}

void publishStatusMode() {
  client.publish(TOPIC_STATUS_MODE, mode.c_str());
  Serial.print("[MQTT] Status mode -> ");
  Serial.println(mode);
}

void publishStatusBuzzer() {
  client.publish(TOPIC_STATUS_BUZZER, buzzerState.c_str());
  Serial.print("[MQTT] Status buzzer -> ");
  Serial.println(buzzerState);
}

void publishStatusServo() {
  client.publish(TOPIC_STATUS_SERVO, String(servoAngle).c_str());
  Serial.print("[MQTT] Status servo -> ");
  Serial.println(servoAngle);
}

// ================= AKTUATOR =================
void setBuzzer(bool on) {
  buzzerState = on ? "ON" : "OFF";
  if (on) {
    tone(BUZZER_PIN, 1000);
  } else {
    noTone(BUZZER_PIN);
  }
  Serial.print("[AKTUATOR] Buzzer (GPIO 4) ");
  Serial.println(buzzerState);
  publishStatusBuzzer();
}

void setServo(int angle) {
  servoAngle = constrain(angle, 0, 180);
  servo.write(servoAngle);
  Serial.print("[AKTUATOR] Servo (GPIO 13) -> ");
  Serial.print(servoAngle);
  Serial.println(" derajat");
  publishStatusServo();
}

// Logika mode AUTO: dipanggil tiap ada data suhu baru dan saat mode diubah ke AUTO
void applyAuto() {
  if (mode != "AUTO" || isnan(lastTemp)) return;
  bool panas = lastTemp > BATAS_SUHU;
  if (buzzerState != (panas ? "ON" : "OFF")) setBuzzer(panas);
  int target = panas ? 90 : 0;
  if (servoAngle != target) setServo(target);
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
    } else if (message == "OFF" || message == "0") {
      ledState = "OFF";
    } else {
      Serial.println("[AKTUATOR] Perintah LED tidak dikenal");
      return;
    }
    applyLed();
    publishStatusLed();

  } else if (t == TOPIC_PWM) {
    pwmValue = constrain(message.toInt(), 0, 255);
    ledState = (pwmValue > 0) ? "ON" : "OFF";
    applyLed();
    Serial.print("[AKTUATOR] LED PWM (GPIO 2) -> ");
    Serial.println(pwmValue);
    publishStatusLed();

  } else if (t == TOPIC_MODE) {
    if (message == "AUTO") {
      mode = "AUTO";
    } else if (message == "MANUAL") {
      mode = "MANUAL";
    } else {
      Serial.println("[MODE] Perintah mode tidak dikenal");
      return;
    }
    publishStatusMode();
    applyAuto();

  } else if (t == TOPIC_BUZZER) {
    if (mode == "AUTO") {
      Serial.println("[MODE] Ditolak: mode AUTO, buzzer diatur otomatis");
      publishStatusBuzzer();
      return;
    }
    if (message == "ON" || message == "1") {
      setBuzzer(true);
    } else if (message == "OFF" || message == "0") {
      setBuzzer(false);
    } else {
      Serial.println("[AKTUATOR] Perintah buzzer tidak dikenal");
    }

  } else if (t == TOPIC_SERVO) {
    if (mode == "AUTO") {
      Serial.println("[MODE] Ditolak: mode AUTO, servo diatur otomatis");
      publishStatusServo();
      return;
    }
    setServo(message.toInt());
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
      client.subscribe(TOPIC_MODE);
      client.subscribe(TOPIC_BUZZER);
      client.subscribe(TOPIC_SERVO);
      Serial.println("[MQTT] Subscribe: LED, PWM, MODE, BUZZER, SERVO");
      publishStatusLed();
      publishStatusMode();
      publishStatusBuzzer();
      publishStatusServo();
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
  lastTemp = t;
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

  applyAuto();
}

// ================= SETUP & LOOP =================
void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  servo.setPeriodHertz(50);
  servo.attach(SERVO_PIN, 500, 2400);
  servo.write(0);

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
