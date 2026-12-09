#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <DHT.h>
#include "secrets.h"

// ---------- Group 1 - Security ----------
#define PIR_PIN       27
#define DOOR_PIN      26
#define SEC_LED_PIN   25
#define TOPIC_SECURITY   "home/security/intrusion"
#define DEVICE_SECURITY  "SecuritySensor01"

// ---------- Group 3 - Environment ----------
#define DHT_PIN       15
#define DHT_TYPE      DHT22
#define SMOKE_PIN     34
#define ENV_LED_PIN   33
#define TOPIC_ENV     "home/environment/data"
#define DEVICE_ENV    "EnvSensor01"

const float TEMP_ALERT_C   = 35.0;
const float SMOKE_ALERT_PC = 40.0;
const unsigned long PUBLISH_INTERVAL = 5000;

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClientSecure net;
PubSubClient client(net);

bool lastIntrusion = false;
unsigned long lastPublish = 0;

void connectWiFi() {
  Serial.print("Connecting to Wi-Fi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi connected");

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.print("Syncing time");
  while (time(nullptr) < 1700000000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println("\nTime synced");
}

void connectAWS() {
  net.setCACert(AWS_CERT_CA);
  net.setCertificate(AWS_CERT_CRT);
  net.setPrivateKey(AWS_CERT_PRIVATE);
  client.setServer(AWS_IOT_ENDPOINT, 8883);
  client.setKeepAlive(60);      // the simulation runs slower than real time
  client.setBufferSize(512);
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to AWS IoT...");
    if (client.connect(THINGNAME)) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.println(client.state());
      delay(3000);
    }
  }
}

// ---------- Group 1 ----------
void publishEvent(bool intrusion, const char* source) {
  char payload[160];
  snprintf(payload, sizeof(payload),
           "{\"intrusion\": %s, \"source\": \"%s\", \"device\": \"%s\"}",
           intrusion ? "true" : "false", source, DEVICE_SECURITY);
  bool ok = client.publish(TOPIC_SECURITY, payload);
  Serial.print("Publish ");
  Serial.print(ok ? "OK: " : "FAILED: ");
  Serial.println(payload);
}

void checkSecurity() {
  bool motion    = digitalRead(PIR_PIN) == HIGH;
  bool doorOpen  = digitalRead(DOOR_PIN) == HIGH;
  bool intrusion = motion || doorOpen;

  digitalWrite(SEC_LED_PIN, intrusion ? HIGH : LOW);

  if (intrusion != lastIntrusion) {          // publish only when the state changes
    const char* source = (motion && doorOpen) ? "pir+door"
                       : motion ? "pir"
                       : doorOpen ? "door" : "none";
    publishEvent(intrusion, source);
    lastIntrusion = intrusion;
  }
}

// ---------- Group 3 ----------
void readAndPublish() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  float smokeLevel = (analogRead(SMOKE_PIN) / 4095.0) * 100.0;

  if (isnan(t) || isnan(h)) {
    Serial.println("DHT22 read error, skipping");
    return;
  }

  bool smoke = smokeLevel >= SMOKE_ALERT_PC;
  bool hot   = t >= TEMP_ALERT_C;
  digitalWrite(ENV_LED_PIN, (smoke || hot) ? HIGH : LOW);   // local alarm

  char payload[256];
  snprintf(payload, sizeof(payload),
           "{\"device\":\"%s\",\"temperature\":%.1f,\"humidity\":%.1f,"
           "\"smoke_level\":%.1f,\"smoke\":%s,\"ts\":%ld}",
           DEVICE_ENV, t, h, smokeLevel, smoke ? "true" : "false", (long)time(nullptr));

  bool ok = client.publish(TOPIC_ENV, payload);
  Serial.print("Publish ");
  Serial.print(ok ? "OK: " : "FAILED: ");
  Serial.println(payload);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  pinMode(DOOR_PIN, INPUT_PULLUP);
  pinMode(SEC_LED_PIN, OUTPUT);
  pinMode(ENV_LED_PIN, OUTPUT);
  dht.begin();
  connectWiFi();
  connectAWS();
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  checkSecurity();                                   // group 1: every 100 ms

  if (millis() - lastPublish >= PUBLISH_INTERVAL) {  // group 3: every 5 s
    lastPublish = millis();
    readAndPublish();
  }

  delay(100);
}