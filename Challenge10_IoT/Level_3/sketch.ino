
// Challenge Level 3 (perbaikan dari sketch.ino milik 2410010585)
// Perubahan utama: urutan inisialisasi servo -> LED -> buzzer, tanpa analogWrite()/tone()

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ESP32Servo.h>

#define DHTPIN 15
#define DHTTYPE DHT22
#define LED_PIN 2
#define BUZZER_PIN 4
#define SERVO_PIN 13

const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;

const char* TOPIC_SUHU          = "iot/2410010585/sensor/suhu";
const char* TOPIC_LED           = "iot/2410010585/aktuator/led";
const char* TOPIC_STATUS_LED    = "iot/2410010585/status/led";
const char* TOPIC_PWM           = "iot/2410010585/aktuator/pwm";
const char* TOPIC_ALARM         = "iot/2410010585/alarm/suhu";
const char* TOPIC_MODE          = "iot/2410010585/mode";
const char* TOPIC_BUZZER        = "iot/2410010585/aktuator/buzzer";
const char* TOPIC_SERVO         = "iot/2410010585/aktuator/servo";
const char* TOPIC_STATUS_SISTEM = "iot/2410010585/status/sistem";   // topik tambahan (bukan dari daftar challenge)

DHT dht(DHTPIN, DHTTYPE);
Servo ventilasiServo;
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastMsg = 0;
const long interval = 5000;          // 5 detik sesuai challenge

String modeSistem = "MANUAL";
String statusLed = "OFF";
String statusBuzzer = "OFF";
int sudutServo = 0;
float suhuTerakhir = NAN;

void setup_wifi() {
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi terhubung!");
}

void kirimStatusSistem() {
  String info = "Mode: " + modeSistem + " | Buzzer: " + statusBuzzer + " | Servo: " + String(sudutServo) + "°";
  client.publish(TOPIC_STATUS_SISTEM, info.c_str());
}

void setBuzzer(bool on) {
  ledcWriteTone(BUZZER_PIN, on ? 1000 : 0);
}

void setServoSudut(int sudut) {
  sudutServo = constrain(sudut, 0, 180);
  ventilasiServo.write(sudutServo);
}

// Logika mode AUTO: suhu > 35 -> buzzer ON + servo 90, selain itu buzzer OFF + servo 0
void terapkanAuto(float suhu) {
  if (suhu > 35.0) {
    setBuzzer(true);
    statusBuzzer = "ON (AUTO)";
    setServoSudut(90);
  } else {
    setBuzzer(false);
    statusBuzzer = "OFF (AUTO)";
    setServoSudut(0);
  }
  Serial.println("[AUTO] Buzzer: " + statusBuzzer + " | Servo: " + String(sudutServo) + "°");
  kirimStatusSistem();
}

void callback(char* topic, byte* payload, unsigned int length) {
  String pesan = "";
  for (unsigned int i = 0; i < length; i++) pesan += (char)payload[i];
  pesan.trim();
  String topikStr = String(topic);

  Serial.println("[MQTT MASUK] " + topikStr + " -> " + pesan);

  if (topikStr == TOPIC_LED) {
    if (pesan == "ON") {
      ledcWrite(LED_PIN, 255);
      statusLed = "ON";
    } else if (pesan == "OFF") {
      ledcWrite(LED_PIN, 0);
      statusLed = "OFF";
    }
    client.publish(TOPIC_STATUS_LED, statusLed.c_str());
  }
  else if (topikStr == TOPIC_PWM) {
    int pwmVal = constrain(pesan.toInt(), 0, 255);
    ledcWrite(LED_PIN, pwmVal);
    statusLed = (pwmVal > 0) ? ("ON (PWM: " + String(pwmVal) + ")") : "OFF";
    client.publish(TOPIC_STATUS_LED, statusLed.c_str());
  }
  else if (topikStr == TOPIC_MODE) {
    if (pesan == "AUTO" || pesan == "MANUAL") {
      modeSistem = pesan;
      Serial.println("[MODE] Berubah ke: " + modeSistem);
      if (modeSistem == "MANUAL") {
        setBuzzer(false);
        statusBuzzer = "OFF";
        setServoSudut(0);
        kirimStatusSistem();
      } else {
        // AUTO: langsung terapkan dengan suhu terakhir, tidak menunggu pembacaan berikutnya
        if (!isnan(suhuTerakhir)) {
          terapkanAuto(suhuTerakhir);
        } else {
          kirimStatusSistem();
        }
      }
    }
  }
  else if (topikStr == TOPIC_BUZZER) {
    if (modeSistem == "MANUAL") {
      if (pesan == "ON") {
        setBuzzer(true);
        statusBuzzer = "ON";
      } else {
        setBuzzer(false);
        statusBuzzer = "OFF";
      }
      Serial.println("[BUZZER MANUAL] " + statusBuzzer);
      kirimStatusSistem();
    } else {
      Serial.println("[DIABAIKAN] Mode sedang AUTO!");
    }
  }
  else if (topikStr == TOPIC_SERVO) {
    if (modeSistem == "MANUAL") {
      setServoSudut(pesan.toInt());
      Serial.println("[SERVO MANUAL] " + String(sudutServo) + "°");
      kirimStatusSistem();
    } else {
      Serial.println("[DIABAIKAN] Mode sedang AUTO!");
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    String clientId = "ESP32-Lvl3-2410010585-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("Terhubung ke broker.emqx.io!");
      client.subscribe(TOPIC_LED);
      client.subscribe(TOPIC_PWM);
      client.subscribe(TOPIC_MODE);
      client.subscribe(TOPIC_BUZZER);
      client.subscribe(TOPIC_SERVO);
      client.publish(TOPIC_STATUS_LED, statusLed.c_str());
      kirimStatusSistem();
    } else {
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  // URUTAN PENTING: servo harus di-attach PERTAMA.
  // ESP32Servo memakai channel LEDC mulai dari channel 0. Jika LED (analogWrite) sudah
  // lebih dulu mengambil channel 0, pin servo ikut menumpang di channel yang sama
  // dan berjalan pada 1 kHz, sehingga servo tidak bergerak.
  ventilasiServo.setPeriodHertz(50);
  ventilasiServo.attach(SERVO_PIN, 500, 2400);
  ventilasiServo.write(0);

  // Setelah servo, LED dan buzzer mengambil channel dan timer yang masih bebas.
  ledcAttach(LED_PIN, 5000, 8);        // PWM LED, nilai 0-255
  ledcWrite(LED_PIN, 0);
  ledcAttach(BUZZER_PIN, 2000, 10);    // buzzer, nada diatur lewat ledcWriteTone()
  ledcWriteTone(BUZZER_PIN, 0);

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
      suhuTerakhir = suhu;
      String suhuStr = String(suhu, 2);
      client.publish(TOPIC_SUHU, suhuStr.c_str());
      Serial.println("[SENSOR] Publish Suhu: " + suhuStr + " °C");

      if (suhu > 35.0) {
        String alarmMsg = "PERINGATAN! Suhu > 35°C (" + suhuStr + " °C)";
        client.publish(TOPIC_ALARM, alarmMsg.c_str());
        Serial.println("[ALARM] " + alarmMsg);
      }

      if (modeSistem == "AUTO") {
        terapkanAuto(suhu);
      }
    }
  }
}
