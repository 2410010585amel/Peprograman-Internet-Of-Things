#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define DHTPIN 15
#define DHTTYPE DHT22
#define LED_PIN 2

const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;

const char* TOPIC_SUHU       = "iot/2410010585/sensor/suhu";
const char* TOPIC_LED        = "iot/2410010585/aktuator/led";
const char* TOPIC_STATUS_LED = "iot/2410010585/status/led";
const char* TOPIC_PWM        = "iot/2410010585/aktuator/pwm";
const char* TOPIC_ALARM      = "iot/2410010585/alarm/suhu";

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastMsg = 0;
const long interval = 5000;
String statusLed = "OFF";

void setup_wifi() {
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi terhubung!");
}

void callback(char* topic, byte* payload, unsigned int length) {
  String pesan = "";
  for (unsigned int i = 0; i < length; i++) pesan += (char)payload[i];
  pesan.trim();
  String topikStr = String(topic);

  Serial.println("[MQTT MASUK] " + topikStr + " -> " + pesan);

  if (topikStr == TOPIC_LED) {
    if (pesan == "ON") {
      analogWrite(LED_PIN, 255);
      statusLed = "ON";
    } else if (pesan == "OFF") {
      analogWrite(LED_PIN, 0);
      statusLed = "OFF";
    }
    client.publish(TOPIC_STATUS_LED, statusLed.c_str());
    Serial.println("[FEEDBACK] Status LED: " + statusLed);
  }
  else if (topikStr == TOPIC_PWM) {
    int pwmVal = constrain(pesan.toInt(), 0, 255);
    analogWrite(LED_PIN, pwmVal);
    statusLed = (pwmVal > 0) ? ("ON (PWM: " + String(pwmVal) + ")") : "OFF";
    client.publish(TOPIC_STATUS_LED, statusLed.c_str());
    Serial.println("[PWM] Kecerahan LED: " + String(pwmVal));
  }
}

void reconnect() {
  while (!client.connected()) {
    String clientId = "ESP32-Lvl2-2410010585-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("Terhubung ke broker.emqx.io!");
      client.subscribe(TOPIC_LED);
      client.subscribe(TOPIC_PWM);
      client.publish(TOPIC_STATUS_LED, statusLed.c_str());
    } else {
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  analogWrite(LED_PIN, 0);
  dht.begin();
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  unsigned long now = millis();
  if (now - lastMsg >= interval) {
    lastMsg = now;
    float suhu = dht.readTemperature();
    if (!isnan(suhu)) {
      String suhuStr = String(suhu, 2);
      client.publish(TOPIC_SUHU, suhuStr.c_str());
      Serial.println("[SENSOR] Publish Suhu: " + suhuStr + " °C");

      if (suhu > 35.0) {
        String alarmMsg = "PERINGATAN! Suhu > 35°C (" + suhuStr + " °C)";
        client.publish(TOPIC_ALARM, alarmMsg.c_str());
        Serial.println("[ALARM] " + alarmMsg);
      }
    }
  }
}