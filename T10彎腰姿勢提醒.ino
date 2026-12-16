/*
 * T10 照服員彎腰姿勢提醒
 * 115智慧雨林人才培育計畫｜STEM專題
 * 零件：ESP32 + MPU6050 + 震動馬達(經電晶體)
 * 功能：開機先站直3秒校準→彎腰超過45°且持續5秒→震動提醒
 */
#include <Wire.h>
#include <MPU6050.h>
#include <WiFi.h>
#include <PubSubClient.h>

// ===== 必改設定 =====
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS="YOUR_WIFI_PASSWORD";
const char* MQTT_IP = "broker.emqx.io"; // 公開 MQTT broker，儀表板/APK/EXE 訂閱同一個；原區網 broker 為 192.168.0.100
const char* DEVICE_ID = "belt01";   // 裝置編號

const float         BEND_DEG = 45;    // 彎腰角度閾值(度)
const unsigned long BEND_MS  = 5000;  // 持續彎腰5秒才提醒
const unsigned long ALERT_MS = 10000; // 兩次提醒至少隔10秒

const int PIN_MOTOR = 25;             // 震動馬達(經S8050電晶體)

MPU6050 imu;
WiFiClient net;
PubSubClient mqtt(net);

float upPitch = 0;        // 站直時的基準角度
bool bent = false;
unsigned long bendStart = 0, lastAlert = 0;
int alertCount = 0;

void buzz(int ms) {
  digitalWrite(PIN_MOTOR, HIGH);
  delay(ms);
  digitalWrite(PIN_MOTOR, LOW);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  imu.begin();
  pinMode(PIN_MOTOR, OUTPUT);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(300);
  mqtt.setServer(MQTT_IP, 1883);
  mqtt.connect(DEVICE_ID);

  // 校準：請先保持站直3秒
  float sum = 0;
  for (int i = 0; i < 30; i++) {
    float p, r;
    imu.getAngle(&p, &r);
    sum += p;
    delay(100);
  }
  upPitch = sum / 30;
  Serial.print("站直基準角度 = ");
  Serial.println(upPitch, 1);
  buzz(200);   // 校準完成提示
}

void loop() {
  if (!mqtt.connected()) mqtt.connect(DEVICE_ID);
  mqtt.loop();

  float p, r;
  imu.getAngle(&p, &r);
  bool bentNow = abs(p - upPitch) > BEND_DEG;

  if (bentNow) {
    if (!bent) { bent = true; bendStart = millis(); }
    else if (millis() - bendStart > BEND_MS && millis() - lastAlert > ALERT_MS) {
      lastAlert = millis();
      alertCount++;
      buzz(1000);
      Serial.println("彎腰太久!");
    }
  } else {
    bent = false;
  }

  // 每10秒上傳提醒次數
  static unsigned long t = 0;
  if (millis() - t > 10000) {
    t = millis();
    if (mqtt.connected())
      mqtt.publish((String("t10/posture/") + DEVICE_ID).c_str(),
                   (String("{\"alert\":") + alertCount + "}").c_str());
  }
}
