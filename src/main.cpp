#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Arduino.h>
#include <HTTPClient.h>
#include <OneButton.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <cmath>

// =======================
// DISCORD MODULE
// =======================
String jsonEscape(const String &input) {
  String output = "";
  for (unsigned int i = 0; i < input.length(); i++) {
    char c = input.charAt(i);
    if (c == '\"')
      output += "\\\"";
    else if (c == '\\')
      output += "\\\\";
    else if (c == '\n')
      output += "\\n";
    else if (c == '\r')
      output += "\\r";
    else if (c == '\t')
      output += "\\t";
    else
      output += c;
  }
  return output;
}

bool sendDiscordMessage(const char *webhookUrl, const String &message) {
  if (WiFi.status() != WL_CONNECTED)
    return false;
  if (webhookUrl == nullptr)
    return false;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  if (!http.begin(client, webhookUrl))
    return false;
  http.addHeader("Content-Type", "application/json");
  String payload = "{\"content\":\"" + jsonEscape(message) +
                   "\",\"username\":\"ESP32 Posture Monitor\"}";
  int httpCode = http.POST(payload);
  http.end();
  return (httpCode >= 200 && httpCode < 300);
}

class AlertingMessage {
private:
  const char *webhookUrl;
  bool firstSend;

public:
  AlertingMessage() : webhookUrl(nullptr), firstSend(true) {}
  void begin(const char *url) {
    webhookUrl = url;
    firstSend = true;
  }
  void resetTimer() { firstSend = true; }
  void update(bool isAlertingState) {
    if (!isAlertingState) {
      firstSend = true;
      return;
    }
    if (firstSend) {
      firstSend = false;
      sendDiscordMessage(
          webhookUrl,
          "⚠️ **Cảnh báo:** Bạn đang ngồi sai tư thế quá thời gian cho phép!");
    }
  }
};

class WaitingMessage {
private:
  const char *webhookUrl;
  bool firstSend;

public:
  WaitingMessage() : webhookUrl(nullptr), firstSend(true) {}
  void begin(const char *url) {
    webhookUrl = url;
    firstSend = true;
  }
  void resetTimer() { firstSend = true; }
  void update(bool isWaitingState) {
    if (!isWaitingState) {
      firstSend = true;
      return;
    }
    if (firstSend) {
      firstSend = false;
      sendDiscordMessage(webhookUrl,
                         "🟢 Hệ thống đang ở trạng thái Chờ (Waiting).");
    }
  }
};

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// =======================
// WIFI + DISCORD CONFIG
// =======================
const char *WIFI_SSID = "Msonn";
const char *WIFI_PASSWORD = "Mson1111";
const char *DISCORD_WEBHOOK_URL =
    "https://discord.com/api/webhooks/1483121868176228442/"
    "ExAlxo2In9na9i5aUuo--8ivZETb0t8ITb015RT61EjAmL2Oe2va7omg7vZVeDo6Bv0u";

AlertingMessage alertingMessage;
WaitingMessage waitingMessage;

// =======================
// HARDWARE PINS
// =======================
#define PIN_LED_RED 14    // Đỏ: Trạng thái chờ / Reset
#define PIN_LED_YELLOW 27 // Vàng: Hiệu chuẩn / Cảnh báo
#define PIN_LED_GREEN 26  // Xanh lá: Giám sát tư thế đúng
#define PIN_BUZZER 13
#define PIN_BUTTON 33 // Đổi từ 12 sang 33 để tránh lỗi boot của ESP32

// =======================
// THRESHOLDS
// =======================
const float THRESHOLD_UPPER = 10.0;

Adafruit_MPU6050 mpu1; // Lưng trên: 0x68
OneButton button(PIN_BUTTON,
                 true); // true = Active LOW, tự động kích hoạt PULLUP của ESP32
Preferences pref;

enum State { IDLE, CALIBRATING, MONITORING, ALERT, RESETTING };
State currentState = IDLE;

// Biến lưu trạng thái bóng đèn để đồng bộ với Web an toàn nhất
int state_ledR = 0;
int state_ledY = 0;
int state_ledG = 0;

void setLed(int pin, int state) {
  digitalWrite(pin, state);
  if (pin == PIN_LED_RED) state_ledR = state;
  else if (pin == PIN_LED_YELLOW) state_ledY = state;
  else if (pin == PIN_LED_GREEN) state_ledG = state;
}

// Biến lưu trữ góc chuẩn
float upper_ref = 0;

// Biến hiện tại
float upper_current = 0;

unsigned long timer1_start = 0;
unsigned long timer2_start = 0;
unsigned long timer1_elapsed = 0;

bool timer1_running = false;
bool timer2_running = false;
bool is_posture_correct = true;
bool mpu_ready = false;

const unsigned long TIME_LIMIT_3MIN = 30 * 1000;  // 3 phút
const unsigned long TIME_CONFIRM_10S = 10 * 1000; // 10 giây

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Dang ket noi WiFi");
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 15000) {
    Serial.print(".");
    delay(500);
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi connected.");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Ket noi WiFi that bai.");
  }
}

// Tính góc nghiêng theta từ accelerometer
float calculateTheta(float ax, float ay, float az) {
  return atan2(-ax, sqrt(ay * ay + az * az)) * 180.0 / M_PI;
}

// Đọc giá trị hiện tại
bool docGiaTriHienTai() {
  sensors_event_t a1, g1, temp1;

  if (!mpu1.getEvent(&a1, &g1, &temp1)) {
    return false;
  }

  upper_current =
      calculateTheta(a1.acceleration.x, a1.acceleration.y, a1.acceleration.z);

  return true;
}

// Phát hiện sai tư thế
bool detectWrongPosture() {
  float abs_upper = std::abs(upper_current - upper_ref);

  if (abs_upper > THRESHOLD_UPPER) {
    return true; // Sai tư thế
  }
  return false; // Đúng tư thế
}

// Hàm gửi dữ liệu lên Web (chỉ gửi dữ liệu góc nghiêng)
void sendDataToWeb() {
  Serial.print("Upper:");
  Serial.print(upper_current);
  Serial.print("\tUpperRef:");
  Serial.print(upper_ref);
  Serial.print("\tUpperThreshold:");
  Serial.println(upper_ref + THRESHOLD_UPPER);
}

void handleClick() {
  if (currentState == IDLE) {
    currentState = CALIBRATING;
    Serial.println("Giai doan 2: Bat dau Hieu chuan...");
  }
}

void handleDoubleClick() {
  currentState = RESETTING;
  Serial.println("Giai doan 5: Tien hanh Reset he thong...");
}

void setup() {
  Serial.begin(115200);
  delay(1000); // Đợi Serial Monitor kết nối
  Serial.println("\n--- BAT DAU KHOI DONG ---");

  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  // Bật đèn đỏ ngay lập tức để báo hiệu code đang chạy
  setLed(PIN_LED_RED, HIGH);

  Serial.println("[1/5] Dang thiet lap WiFi...");
  connectWiFi();

  Serial.println("[2/5] Khoi tao Discord...");
  alertingMessage.begin(DISCORD_WEBHOOK_URL);
  waitingMessage.begin(DISCORD_WEBHOOK_URL);

  Serial.println("[3/5] Khoi tao MPU1 (SDA:21, SCL:22)...");
  Wire.begin();
  bool m1 = mpu1.begin(0x68, &Wire);
  if (!m1) {
    Serial.println("Khong tim thay MPU6050 con 1!");
  }

  if (m1) {
    mpu_ready = true;
  } else {
    mpu_ready = false;
    Serial.println("-> BO QUA CAM BIEN: Vi thieu cam bien nen mach se tam thoi "
                   "vo hieu hoa I2C de khong bi treo nut nhan!");
  }

  Serial.println("[5/5] Khoi tao Nut nhan & Preferences...");
  button.attachClick(handleClick);
  button.attachDoubleClick(handleDoubleClick);

  pref.begin("posture", false);
  upper_ref = pref.getFloat("upper_ref", 0);

  Serial.println("Giai doan 1: Khoi dong xong. Chuyen sang Cho.");
}

void loop() {
  button.tick();

  if (mpu_ready) {
    if (docGiaTriHienTai()) {
      is_posture_correct =
          !detectWrongPosture(); // false nếu sai tư thế, true nếu đúng
    }
  } else {
    // Nếu phần cứng MPU bị lỗi, ép kết quả là đúng tư thế để người dùng test
    // được nút bấm
    is_posture_correct = true;
  }

  static unsigned long last_print = 0;
  if (millis() - last_print > 100) { // Cập nhật nhanh hơn (100ms) để biểu đồ mượt mà
    last_print = millis();
    sendDataToWeb();
  }

  // Cập nhật trạng thái Discord
  waitingMessage.update(currentState == IDLE);
  alertingMessage.update(currentState == ALERT && !is_posture_correct);

  switch (currentState) {
  case IDLE: {
    setLed(PIN_LED_RED, HIGH);
    setLed(PIN_LED_YELLOW, LOW);
    setLed(PIN_LED_GREEN, LOW);
    digitalWrite(PIN_BUZZER, LOW);
    break;
  }

  case CALIBRATING: {
    setLed(PIN_LED_RED, LOW);
    setLed(PIN_LED_YELLOW, HIGH);
    setLed(PIN_LED_GREEN, LOW);

    Serial.println("Dang thu thap du lieu hieu chuan...");
    float sumUpper = 0;
    int count = 0;
    for (int i = 0; i < 50; i++) {
      if (mpu_ready && docGiaTriHienTai()) {
        sumUpper += upper_current;
        count++;
      }
      sendDataToWeb(); // Cập nhật đèn vàng lên Web trong lúc hiệu chuẩn
      delay(100);
    }

    if (count > 0) {
      upper_ref = sumUpper / count;

      pref.putFloat("upper_ref", upper_ref);

      Serial.println("Hieu chuan thanh cong!");
      Serial.print("Upper Ref: ");
      Serial.println(upper_ref);
    }

    setLed(PIN_LED_YELLOW, LOW);
    setLed(PIN_LED_GREEN, HIGH);

    timer1_running = false;
    timer2_running = false;
    timer1_elapsed = 0;
    currentState = MONITORING;
    Serial.println("Giai doan 3: Bat dau Giam sat.");
    break;
  }

  case MONITORING: {
    setLed(PIN_LED_RED, LOW);

    if (is_posture_correct) {
      setLed(PIN_LED_GREEN, HIGH);
      setLed(PIN_LED_YELLOW, LOW);

      if (timer1_running) {
        if (!timer2_running) {
          timer2_start = millis();
          timer2_running = true;
          // Tạm dừng Timer 1
          timer1_elapsed = millis() - timer1_start;
          timer1_running = false;
          Serial.println("Ngoi dung lai. Kich hoat Timer 2 (10s)...");
        }
      } else if (timer2_running) {
        if (millis() - timer2_start >= TIME_CONFIRM_10S) {
          timer2_running = false;
          timer1_elapsed = 0;
          Serial.println("Timer 2 dat 10s. Da reset Timer 1.");
        }
      }
    } else {
      setLed(PIN_LED_GREEN, LOW);
      setLed(PIN_LED_YELLOW, HIGH);

      if (timer2_running) {
        timer2_running = false;
        Serial.println("Ngoi sai lai! Huy Timer 2.");
        // Tiếp tục Timer 1
        timer1_start = millis() - timer1_elapsed;
        timer1_running = true;
      }

      if (!timer1_running) {
        timer1_start = millis();
        timer1_running = true;
        timer1_elapsed = 0;
        Serial.println("Kich hoat Timer 1 (30s)...");
      } else {
        timer1_elapsed = millis() - timer1_start;
        if (timer1_elapsed >= TIME_LIMIT_3MIN) {
          currentState = ALERT;
          timer2_running = false;
          alertingMessage.resetTimer(); // Reset timer để gửi discord ngay lập tức
          Serial.println("Giai doan 4: CANH BAO! (Timer 1 dat 30s)");
        }
      }
    }
    break;
  }

  case ALERT: {
    setLed(PIN_LED_RED, LOW);
    setLed(PIN_LED_GREEN, LOW);

    if (is_posture_correct) {
      digitalWrite(PIN_BUZZER, LOW);
      setLed(PIN_LED_YELLOW, LOW);

      if (!timer2_running) {
        timer2_start = millis();
        timer2_running = true;
        Serial.println(
            "Ngoi dung lai. Bat dau Timer 2 (10s) de thoat canh bao...");
      } else if (millis() - timer2_start >= TIME_CONFIRM_10S) {
        timer1_running = false;
        timer2_running = false;
        timer1_elapsed = 0;
        currentState = MONITORING;
        Serial.println("Thoat canh bao. Quay ve Giam sat.");
      }
    } else {
      if (timer2_running) {
        timer2_running = false;
        Serial.println("Ngoi sai lai! Tiep tuc canh bao.");
      }

      bool blinkState = (millis() / 500) % 2;
      setLed(PIN_LED_YELLOW, blinkState);
      digitalWrite(PIN_BUZZER, blinkState);
    }
    break;
  }

  case RESETTING: {
    digitalWrite(PIN_BUZZER, LOW);
    setLed(PIN_LED_YELLOW, LOW);
    setLed(PIN_LED_GREEN, LOW);

    for (int i = 0; i < 3; i++) {
      setLed(PIN_LED_RED, HIGH);
      sendDataToWeb(); // Cập nhật nháy đèn đỏ lên Web
      delay(300);
      setLed(PIN_LED_RED, LOW);
      sendDataToWeb(); // Cập nhật tắt đèn đỏ lên Web
      delay(300);
    }

    pref.remove("upper_ref");
    upper_ref = 0;

    timer1_running = false;
    timer2_running = false;
    timer1_elapsed = 0;

    waitingMessage.resetTimer(); // Reset timer để gửi Discord ngay lập tức
    currentState = IDLE;
    Serial.println("Hoan tat Reset. Tro ve trang thai Cho.");
    break;
  }
  }
}
