// ============================================================
//  HỆ THỐNG GIÁM SÁT CHẤT LƯỢNG NƯỚC SÔNG, HỒ
//  ĐỀ TÀI 51 — NHÓM 08 — v2.0 FULL HARDWARE
//  GVHD: ThS. Đinh Huy Hoàng | Môn: Internet of Things
// ============================================================
//  NÂNG CẤP v2.0:
//  + LED 3 màu (Xanh/Vàng/Đỏ) theo WQI
//  + Buzzer cảnh báo 4 mức âm thanh
//  + 3 Nút nhấn vật lý (Reset / Mode / Scenario)
//  + LCD 16x2 I2C hiển thị tại chỗ
//  + DS18B20 chống nước (thay DHT22)
//  + LED trạng thái WiFi & MQTT
//  + Điện trở bảo vệ mạch (220Ω LED, 4.7kΩ DS18B20)
// ============================================================

#include <WiFi.h>
#include <PubSubClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ArduinoJson.h>
#include <LiquidCrystal_I2C.h>

// ============================================================
// THÔNG TIN CẤU HÌNH WIFI & MQTT
// ============================================================
const char* ssid     = "Wokwi-GUEST";
const char* password = "";

const char* mqtt_server_primary = "broker.hivemq.com";
const char* mqtt_server_backup  = "test.mosquitto.org";
const char* mqtt_server         = mqtt_server_primary;
const int   mqtt_port           = 1883;

const char* topic_data = "iot_huit_2026/nhom08_dt51/tram1/data";
const char* topic_base = "iot_huit_2026/nhom08_dt51/tram1/";

// ============================================================
// CẤU HÌNH CHÂN CẢM BIẾN
// ============================================================
#define PIN_POT_PH   34   // Biến trở giả lập pH (0–14)
#define PIN_POT_DO   35   // Biến trở giả lập DO (0–10 mg/L)
#define PIN_POT_NTU  32   // Biến trở giả lập NTU (0–200)
#define PIN_DS18B20   4   // DS18B20 chống nước (1-Wire)
#define PIN_TRIG      5   // HC-SR04 Trigger
#define PIN_ECHO     18   // HC-SR04 Echo

// ============================================================
// CẤU HÌNH CHÂN ĐÈN LED
// ============================================================
#define PIN_LED_GREEN  25  // LED Xanh — WQI Tốt (≥76)
#define PIN_LED_YELLOW 26  // LED Vàng — WQI Trung bình (51–75)
#define PIN_LED_RED    27  // LED Đỏ   — WQI Xấu / Lũ (≤50)
#define PIN_LED_WIFI    2  // LED Xanh dương — WiFi OK (onboard)
#define PIN_LED_MQTT   15  // LED Cam — MQTT OK

// ============================================================
// CẤU HÌNH BUZZER & NÚT NHẤN
// ============================================================
#define PIN_BUZZER     33  // Active Buzzer (qua transistor BC547)
#define PIN_BTN_RESET  13  // Nút TRẮNG — Reset alarm
#define PIN_BTN_MODE   14  // Nút XANH  — Chuyển Auto/Manual
#define PIN_BTN_SCEN   12  // Nút ĐỎ   — Lần lượt kịch bản demo

// ============================================================
// CẤU HÌNH LCD I2C
// ============================================================
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ============================================================
// CẤU HÌNH CẢM BIẾN DS18B20
// ============================================================
OneWire oneWire(PIN_DS18B20);
DallasTemperature ds18b20(&oneWire);

// ============================================================
// KHỞI TẠO MQTT & WIFI
// ============================================================
WiFiClient   espClient;
PubSubClient client(espClient);

// ============================================================
// BIẾN TRẠNG THÁI HỆ THỐNG
// ============================================================
unsigned long lastMsg      = 0;
unsigned long lastLcdSwap  = 0;
unsigned long lastBuzzer   = 0;
unsigned long lastLedBlink = 0;

const long interval        = 5000;   // Chu kỳ gửi MQTT (ms)
const long lcdSwapInterval = 3000;   // Thời gian mỗi màn LCD (ms)
int        lcdPage         = 0;      // Trang LCD hiện tại (0–3)

bool   alarmActive    = false;  // Trạng thái alarm đang kêu
bool   ledRedBlink    = false;  // LED đỏ có nhấp nháy không
bool   ledBlinkState  = false;  // Trạng thái nhấp nháy hiện tại
int    buzzerLevel    = 0;      // 0=tắt 1=nhẹ 2=cảnh báo 3=khẩn cấp
int    currentScenario = 0;     // Kịch bản demo đang chạy

// ============================================================
// CHẾ ĐỘ VẬN HÀNH
// ============================================================
bool serial_override = false;   // true = Manual, false = Auto (cảm biến)
float sim_ph    = 7.25;
float sim_do    = 6.80;
float sim_ntu   = 25.0;
float sim_tss   = 30.0;
float sim_temp  = 28.0;
float sim_level = 1.50;

// Dữ liệu cảm biến cuối cùng (dùng cho LCD)
float last_ph, last_do, last_ntu, last_tss, last_temp, last_level;
float last_wqi = 100.0;
String last_status = "TOT";

// ============================================================
// DEBOUNCE NÚT NHẤN
// ============================================================
unsigned long lastDebounce_reset = 0;
unsigned long lastDebounce_mode  = 0;
unsigned long lastDebounce_scen  = 0;
bool          lastBtn_reset = HIGH;
bool          lastBtn_mode  = HIGH;
bool          lastBtn_scen  = HIGH;
const int     DEBOUNCE_MS   = 50;

// ============================================================
// HÀM KẾT NỐI WIFI
// ============================================================
void setup_wifi() {
  delay(100);
  Serial.println("\n=============================================");
  Serial.print("[WiFi] Đang kết nối mạng: ");
  Serial.println(ssid);

  // Nhấp nháy LED WiFi khi đang kết nối
  WiFi.begin(ssid, password);
  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 20) {
    delay(500);
    Serial.print(".");
    digitalWrite(PIN_LED_WIFI, !digitalRead(PIN_LED_WIFI)); // nhấp nháy
    retries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    digitalWrite(PIN_LED_WIFI, HIGH); // WiFi OK → sáng liên tục
    Serial.println("\n[WiFi] Kết nối thành công!");
    Serial.print("[WiFi] Địa chỉ IP ESP32: ");
    Serial.println(WiFi.localIP());
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("WiFi: OK");
    lcd.setCursor(0, 1); lcd.print(WiFi.localIP());
    delay(1500);
  } else {
    digitalWrite(PIN_LED_WIFI, LOW);
    Serial.println("\n[WiFi] Thất bại — sẽ thử lại trong loop.");
  }
}

// ============================================================
// HÀM KẾT NỐI MQTT (CÓ FAILOVER)
// ============================================================
void reconnect() {
  int retryCount = 0;
  while (!client.connected()) {
    digitalWrite(PIN_LED_MQTT, LOW); // MQTT mất kết nối
    Serial.print("[MQTT] Đang kết nối tới Broker: ");
    Serial.print(mqtt_server);
    Serial.print("...");

    String clientId = "ESP32_WaterNode1_" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println(" Thành công! [OK]");
      digitalWrite(PIN_LED_MQTT, HIGH); // MQTT OK → sáng
      break;
    } else {
      Serial.print(" Thất bại, rc=");
      Serial.print(client.state());
      Serial.println(" — Thử lại sau 2 giây...");
      retryCount++;
      if (retryCount >= 4) {
        if (strcmp(mqtt_server, mqtt_server_primary) == 0) {
          mqtt_server = mqtt_server_backup;
          Serial.println("[MQTT Failover] Chuyển sang: test.mosquitto.org");
        } else {
          mqtt_server = mqtt_server_primary;
          Serial.println("[MQTT Failover] Quay lại: broker.hivemq.com");
        }
        client.setServer(mqtt_server, mqtt_port);
        retryCount = 0;
      }
      delay(2000);
    }
  }
}

// ============================================================
// HÀM ĐO MỰC NƯỚC (HC-SR04)
// ============================================================
float readWaterLevel() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duration = pulseIn(PIN_ECHO, HIGH, 30000);
  if (duration == 0) return 1.50; // Giá trị an toàn mặc định

  float distance_m = (duration * 0.0343) / 2.0 / 100.0;
  float level = distance_m;
  if (level < 0.0) level = 0.0;
  if (level > 4.0) level = 4.0;
  return level;
}

// ============================================================
// HÀM TÍNH WQI (Giống logic backend app.py)
// ============================================================
float calcWQI(float ph, float do_val, float tss, float temp) {
  // Nội suy q_pH
  float q_ph;
  if (ph <= 4.0)       q_ph = 0;
  else if (ph <= 6.0)  q_ph = (ph - 4.0) / (6.0 - 4.0) * 25.0;
  else if (ph <= 7.0)  q_ph = 25.0 + (ph - 6.0) / (7.0 - 6.0) * 75.0;
  else if (ph <= 8.5)  q_ph = 100.0 - (ph - 7.0) / (8.5 - 7.0) * 25.0;
  else if (ph <= 9.0)  q_ph = 75.0 - (ph - 8.5) / (9.0 - 8.5) * 50.0;
  else                 q_ph = 0;
  if (q_ph < 0) q_ph = 0;
  if (q_ph > 100) q_ph = 100;

  // Nội suy q_DO
  float q_do;
  if (do_val <= 0)      q_do = 0;
  else if (do_val < 2)  q_do = do_val / 2.0 * 10.0;
  else if (do_val < 5)  q_do = 10.0 + (do_val - 2.0) / 3.0 * 40.0;
  else if (do_val < 7)  q_do = 50.0 + (do_val - 5.0) / 2.0 * 50.0;
  else                  q_do = 100.0;
  if (q_do < 0) q_do = 0;
  if (q_do > 100) q_do = 100;

  // Nội suy q_TSS
  float q_tss;
  if (tss <= 0)         q_tss = 100;
  else if (tss <= 20)   q_tss = 100.0 - (tss / 20.0) * 25.0;
  else if (tss <= 50)   q_tss = 75.0  - (tss - 20.0) / 30.0 * 25.0;
  else if (tss <= 100)  q_tss = 50.0  - (tss - 50.0) / 50.0 * 25.0;
  else if (tss <= 200)  q_tss = 25.0  - (tss - 100.0) / 100.0 * 25.0;
  else                  q_tss = 0;
  if (q_tss < 0) q_tss = 0;
  if (q_tss > 100) q_tss = 100;

  // Nội suy q_Temp
  float q_temp;
  if (temp < 10 || temp > 40) q_temp = 0;
  else if (temp < 24)         q_temp = (temp - 10.0) / 14.0 * 50.0;
  else if (temp <= 32)        q_temp = 100.0 - abs(temp - 28.0) / 4.0 * 25.0;
  else                        q_temp = 100.0 - (temp - 32.0) / 8.0 * 100.0;
  if (q_temp < 0) q_temp = 0;
  if (q_temp > 100) q_temp = 100;

  // WQI trọng số
  float wqi_raw = 0.35 * q_do + 0.30 * q_ph + 0.25 * q_tss + 0.10 * q_temp;

  // q_min Gate
  float q_min = min({q_ph, q_do, q_tss, q_temp});
  float wqi;
  if (q_min == 0)       wqi = 0;
  else if (q_min < 20)  wqi = min(wqi_raw, q_min + 5.0f);
  else if (q_min < 45)  wqi = min(wqi_raw, q_min + 15.0f);
  else                  wqi = wqi_raw;

  if (wqi < 0)   wqi = 0;
  if (wqi > 100) wqi = 100;
  return wqi;
}

// ============================================================
// HÀM CẬP NHẬT ĐÈN LED CẢNH BÁO (theo WQI + mực nước)
// ============================================================
void updateLEDandBuzzer(float wqi, float level) {
  bool flood   = (level > 2.5);
  bool dry     = (level < 0.5);

  // Xác định mức cảnh báo
  if (alarmActive) {
    // Alarm đã bị reset bởi nút → giữ tắt cho đến khi điều kiện đổi
  }

  if (flood) {
    // ĐỎ nhấp nháy 2Hz + Buzzer hú khẩn cấp
    ledRedBlink  = true;
    buzzerLevel  = 3;
    last_status  = "LU NGUY HIEM";
    alarmActive  = true;
  } else if (dry) {
    // VÀNG nhấp nháy + Buzzer bíp ngắn
    ledRedBlink  = false;
    buzzerLevel  = 1;
    last_status  = "MUC NUOC CAN";
    alarmActive  = true;
  } else if (wqi >= 76) {
    // XANH sáng liên tục
    digitalWrite(PIN_LED_GREEN,  HIGH);
    digitalWrite(PIN_LED_YELLOW, LOW);
    digitalWrite(PIN_LED_RED,    LOW);
    ledRedBlink  = false;
    buzzerLevel  = 0;
    last_status  = "TOT";
    alarmActive  = false;
  } else if (wqi >= 51) {
    // VÀNG sáng liên tục
    digitalWrite(PIN_LED_GREEN,  LOW);
    digitalWrite(PIN_LED_YELLOW, HIGH);
    digitalWrite(PIN_LED_RED,    LOW);
    ledRedBlink  = false;
    buzzerLevel  = 1;
    last_status  = "TRUNG BINH";
    alarmActive  = false;
  } else if (wqi >= 26) {
    // ĐỎ sáng + Buzzer bíp 2 lần/5s
    digitalWrite(PIN_LED_GREEN,  LOW);
    digitalWrite(PIN_LED_YELLOW, LOW);
    digitalWrite(PIN_LED_RED,    HIGH);
    ledRedBlink  = false;
    buzzerLevel  = 2;
    last_status  = "O NHIEM";
    alarmActive  = true;
  } else {
    // ĐỎ nhấp nháy + Buzzer hú liên tục
    digitalWrite(PIN_LED_GREEN,  LOW);
    digitalWrite(PIN_LED_YELLOW, LOW);
    ledRedBlink  = true;
    buzzerLevel  = 3;
    last_status  = "O NHIEM NANG";
    alarmActive  = true;
  }
}

// ============================================================
// HÀM XỬ LÝ NHẤP NHÁY LED & BUZZER (gọi mỗi loop)
// ============================================================
void handleLEDBlink() {
  unsigned long now = millis();

  if (ledRedBlink) {
    if (now - lastLedBlink >= 250) { // 2Hz nhấp nháy
      lastLedBlink = now;
      ledBlinkState = !ledBlinkState;
      digitalWrite(PIN_LED_RED, ledBlinkState ? HIGH : LOW);
      // Khi lũ: đỏ nhấp nháy, tắt xanh/vàng
      digitalWrite(PIN_LED_GREEN,  LOW);
      if (last_status == "MUC NUOC CAN") {
        digitalWrite(PIN_LED_YELLOW, ledBlinkState ? HIGH : LOW);
        digitalWrite(PIN_LED_RED,    LOW);
      }
    }
  }
}

// ============================================================
// HÀM XỬ LÝ BUZZER (gọi mỗi loop)
// ============================================================
void handleBuzzer() {
  unsigned long now = millis();

  if (buzzerLevel == 0) {
    digitalWrite(PIN_BUZZER, LOW);
  } else if (buzzerLevel == 1) {
    // Bíp 1 lần mỗi 30 giây
    if (now - lastBuzzer >= 30000) {
      lastBuzzer = now;
      digitalWrite(PIN_BUZZER, HIGH); delay(100); digitalWrite(PIN_BUZZER, LOW);
    }
  } else if (buzzerLevel == 2) {
    // Bíp 2 lần mỗi 5 giây
    if (now - lastBuzzer >= 5000) {
      lastBuzzer = now;
      digitalWrite(PIN_BUZZER, HIGH); delay(150); digitalWrite(PIN_BUZZER, LOW);
      delay(200);
      digitalWrite(PIN_BUZZER, HIGH); delay(150); digitalWrite(PIN_BUZZER, LOW);
    }
  } else if (buzzerLevel == 3) {
    // Hú liên tục (toggle 500ms)
    if (now - lastBuzzer >= 500) {
      lastBuzzer = now;
      digitalWrite(PIN_BUZZER, !digitalRead(PIN_BUZZER));
    }
  }
}

// ============================================================
// HÀM HIỂN THỊ LCD (luân phiên 4 màn)
// ============================================================
void updateLCD() {
  unsigned long now = millis();
  if (now - lastLcdSwap < lcdSwapInterval) return;
  lastLcdSwap = now;
  lcdPage = (lcdPage + 1) % 4;

  lcd.clear();
  if (lcdPage == 0) {
    // Màn 1: pH, DO, NTU
    lcd.setCursor(0, 0);
    lcd.print("pH:"); lcd.print(last_ph, 2);
    lcd.print(" DO:"); lcd.print(last_do, 1);
    lcd.setCursor(0, 1);
    lcd.print("NTU:"); lcd.print(last_ntu, 0);
    lcd.print(" WQI:"); lcd.print((int)last_wqi);
  } else if (lcdPage == 1) {
    // Màn 2: Nhiệt độ, Mực nước
    lcd.setCursor(0, 0);
    lcd.print("Nhiet:"); lcd.print(last_temp, 1); lcd.print("C");
    lcd.setCursor(0, 1);
    lcd.print("Muc nuoc:"); lcd.print(last_level, 2); lcd.print("m");
  } else if (lcdPage == 2) {
    // Màn 3: Trạng thái WQI
    lcd.setCursor(0, 0);
    lcd.print("TRANG THAI:");
    lcd.setCursor(0, 1);
    lcd.print(last_status);
  } else {
    // Màn 4: Cảnh báo (nếu có) hoặc chế độ
    if (alarmActive) {
      lcd.setCursor(0, 0); lcd.print("!!! CANH BAO !!!");
      lcd.setCursor(0, 1); lcd.print(last_status);
    } else {
      lcd.setCursor(0, 0);
      lcd.print(serial_override ? "CHE DO: MANUAL" : "CHE DO: AUTO");
      lcd.setCursor(0, 1);
      lcd.print("Kich ban: "); lcd.print(currentScenario);
    }
  }
}

// ============================================================
// HÀM XỬ LÝ NÚT NHẤN (Debounce)
// ============================================================
void handleButtons() {
  unsigned long now = millis();

  // --- NÚT RESET (GPIO 13) ---
  bool state_reset = digitalRead(PIN_BTN_RESET);
  if (state_reset == LOW && lastBtn_reset == HIGH && (now - lastDebounce_reset) > DEBOUNCE_MS) {
    lastDebounce_reset = now;
    // Reset alarm: tắt còi, tắt LED đỏ nhấp nháy
    alarmActive   = false;
    ledRedBlink   = false;
    buzzerLevel   = 0;
    digitalWrite(PIN_BUZZER,     LOW);
    digitalWrite(PIN_LED_RED,    LOW);
    digitalWrite(PIN_LED_YELLOW, LOW);
    Serial.println("\n>>> [BTN RESET] Đã tắt cảnh báo! Hệ thống trở về bình thường <<<");
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("ALARM RESET OK");
    lcd.setCursor(0, 1); lcd.print("He thong: ON");
    delay(1000);
  }
  lastBtn_reset = state_reset;

  // --- NÚT MODE (GPIO 14) ---
  bool state_mode = digitalRead(PIN_BTN_MODE);
  if (state_mode == LOW && lastBtn_mode == HIGH && (now - lastDebounce_mode) > DEBOUNCE_MS) {
    lastDebounce_mode = now;
    serial_override = !serial_override;
    if (!serial_override) currentScenario = 0;
    Serial.print("\n>>> [BTN MODE] Chuyển sang chế độ: ");
    Serial.println(serial_override ? "MANUAL (kịch bản demo)" : "AUTO (đọc cảm biến)");
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("CHE DO:");
    lcd.setCursor(0, 1); lcd.print(serial_override ? "MANUAL" : "AUTO - CAM BIEN");
    delay(1000);
  }
  lastBtn_mode = state_mode;

  // --- NÚT SCENARIO (GPIO 12) ---
  bool state_scen = digitalRead(PIN_BTN_SCEN);
  if (state_scen == LOW && lastBtn_scen == HIGH && (now - lastDebounce_scen) > DEBOUNCE_MS) {
    lastDebounce_scen = now;
    if (!serial_override) {
      serial_override = true; // Tự động chuyển manual
    }
    currentScenario = (currentScenario % 4) + 1; // 1→2→3→4→1
    switch (currentScenario) {
      case 1:
        sim_ph=7.25; sim_do=6.85; sim_ntu=25.0;  sim_tss=30.0;  sim_temp=28.0; sim_level=1.50;
        Serial.println("\n>>> [BTN SCN] KỊCH BẢN 1: Nước đạt chuẩn QCVN 08 <<<");
        break;
      case 2:
        sim_ph=4.10; sim_do=4.20; sim_ntu=35.0;  sim_tss=42.0;  sim_temp=28.5; sim_level=1.50;
        Serial.println("\n>>> [BTN SCN] KỊCH BẢN 2: Ô nhiễm axit (pH=4.1) <<<");
        break;
      case 3:
        sim_ph=6.80; sim_do=5.20; sim_ntu=140.0; sim_tss=168.0; sim_temp=27.0; sim_level=2.85;
        Serial.println("\n>>> [BTN SCN] KỊCH BẢN 3: Mưa lũ nước đục (Lũ>2.5m) <<<");
        break;
      case 4:
        sim_ph=7.20; sim_do=4.10; sim_ntu=30.0;  sim_tss=36.0;  sim_temp=38.5; sim_level=1.50;
        Serial.println("\n>>> [BTN SCN] KỊCH BẢN 4: Xả thải nhiệt (>32°C) <<<");
        break;
    }
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("KICH BAN: "); lcd.print(currentScenario);
    lcd.setCursor(0, 1); lcd.print("Dang chay...");
    delay(800);
  }
  lastBtn_scen = state_scen;
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  analogReadResolution(12); // ADC 12-bit (0–4095)

  // Chân cảm biến
  pinMode(PIN_POT_PH,  INPUT);
  pinMode(PIN_POT_DO,  INPUT);
  pinMode(PIN_POT_NTU, INPUT);
  pinMode(PIN_TRIG,    OUTPUT);
  pinMode(PIN_ECHO,    INPUT);

  // Chân LED
  pinMode(PIN_LED_GREEN,  OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED,    OUTPUT);
  pinMode(PIN_LED_WIFI,   OUTPUT);
  pinMode(PIN_LED_MQTT,   OUTPUT);

  // Chân Buzzer
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Chân nút nhấn (INPUT_PULLUP — Active LOW)
  pinMode(PIN_BTN_RESET, INPUT_PULLUP);
  pinMode(PIN_BTN_MODE,  INPUT_PULLUP);
  pinMode(PIN_BTN_SCEN,  INPUT_PULLUP);

  // Khởi tạo LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("EIGHT v2.0");
  lcd.setCursor(0, 1); lcd.print("Dang khoi dong...");
  delay(1500);

  // Khởi tạo DS18B20
  ds18b20.begin();

  // Kết nối WiFi
  setup_wifi();

  // Kết nối MQTT
  client.setServer(mqtt_server, mqtt_port);

  // Test LED khi khởi động (chạy tuần tự)
  Serial.println("[INIT] Kiểm tra LED...");
  digitalWrite(PIN_LED_RED,    HIGH); delay(300); digitalWrite(PIN_LED_RED,    LOW);
  digitalWrite(PIN_LED_YELLOW, HIGH); delay(300); digitalWrite(PIN_LED_YELLOW, LOW);
  digitalWrite(PIN_LED_GREEN,  HIGH); delay(300); digitalWrite(PIN_LED_GREEN,  LOW);
  digitalWrite(PIN_LED_WIFI,   HIGH); delay(300); digitalWrite(PIN_LED_WIFI,   LOW);
  digitalWrite(PIN_LED_MQTT,   HIGH); delay(300); digitalWrite(PIN_LED_MQTT,   LOW);
  digitalWrite(PIN_BUZZER,     HIGH); delay(150); digitalWrite(PIN_BUZZER,     LOW);

  Serial.println("=============================================");
  Serial.println("  HỆ THỐNG GIÁM SÁT CHẤT LƯỢNG NƯỚC (v2.0)");
  Serial.println("  ĐỀ TÀI 51 - NHÓM 08");
  Serial.println("=============================================");
  Serial.println("  [NÚT VẬT LÝ]");
  Serial.println("  Nút TRẮNG (GPIO 13): Reset Alarm");
  Serial.println("  Nút XANH  (GPIO 14): Chuyển Auto/Manual");
  Serial.println("  Nút ĐỎ   (GPIO 12): Lần lượt kịch bản 1→2→3→4");
  Serial.println("  [SERIAL MONITOR] Gõ 1-4 để chọn kịch bản, 0 để về Auto");
  Serial.println("=============================================");

  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("SAN SANG!");
  lcd.setCursor(0, 1); lcd.print("EIGHT v2.0 Ready");
  delay(1000);
}

// ============================================================
// LOOP CHÍNH
// ============================================================
void loop() {
  // 1. Giữ kết nối MQTT
  if (!client.connected()) {
    digitalWrite(PIN_LED_MQTT, LOW);
    reconnect();
  }
  client.loop();

  // 2. Kiểm tra WiFi (cập nhật LED)
  if (WiFi.status() == WL_CONNECTED) {
    digitalWrite(PIN_LED_WIFI, HIGH);
  } else {
    digitalWrite(PIN_LED_WIFI, !digitalRead(PIN_LED_WIFI)); // nhấp nháy khi mất wifi
    delay(500);
  }

  // 3. Xử lý nút nhấn vật lý
  handleButtons();

  // 4. Xử lý phím Serial Monitor (tương thích ngược)
  if (Serial.available()) {
    char cmd = Serial.read();
    if (cmd == '1') {
      serial_override = true; currentScenario = 1;
      sim_ph=7.25; sim_do=6.85; sim_ntu=25.0;  sim_tss=30.0;  sim_temp=28.0; sim_level=1.50;
      Serial.println("\n>>> [SERIAL] KỊCH BẢN 1: Nước đạt chuẩn QCVN 08 <<<");
    } else if (cmd == '2') {
      serial_override = true; currentScenario = 2;
      sim_ph=4.10; sim_do=4.20; sim_ntu=35.0;  sim_tss=42.0;  sim_temp=28.5; sim_level=1.50;
      Serial.println("\n>>> [SERIAL] KỊCH BẢN 2: Ô nhiễm axit (pH=4.1) <<<");
    } else if (cmd == '3') {
      serial_override = true; currentScenario = 3;
      sim_ph=6.80; sim_do=5.20; sim_ntu=140.0; sim_tss=168.0; sim_temp=27.0; sim_level=2.85;
      Serial.println("\n>>> [SERIAL] KỊCH BẢN 3: Mưa lũ nước đục <<<");
    } else if (cmd == '4') {
      serial_override = true; currentScenario = 4;
      sim_ph=7.20; sim_do=4.10; sim_ntu=30.0;  sim_tss=36.0;  sim_temp=38.5; sim_level=1.50;
      Serial.println("\n>>> [SERIAL] KỊCH BẢN 4: Xả thải nhiệt <<<");
    } else if (cmd == '0') {
      serial_override = false; currentScenario = 0;
      Serial.println("\n>>> [SERIAL] Chuyển về AUTO — đọc từ cảm biến <<<");
    }
  }

  // 5. Nhấp nháy LED & Buzzer (chạy liên tục)
  handleLEDBlink();
  handleBuzzer();

  // 6. Cập nhật LCD luân phiên
  updateLCD();

  // 7. Đọc và gửi dữ liệu theo chu kỳ
  unsigned long now = millis();
  if (now - lastMsg >= interval) {
    lastMsg = now;

    float ph, do_val, ntu, tss, temp, level;

    if (serial_override) {
      ph     = sim_ph;
      do_val = sim_do;
      ntu    = sim_ntu;
      tss    = sim_tss;
      temp   = sim_temp;
      level  = sim_level;
    } else {
      // Đọc pH (ADC 12-bit → 0–14)
      int raw_ph = analogRead(PIN_POT_PH);
      ph = (raw_ph / 4095.0) * 14.0;

      // Đọc DO (ADC 12-bit → 0–10 mg/L)
      int raw_do = analogRead(PIN_POT_DO);
      do_val = (raw_do / 4095.0) * 10.0;

      // Đọc Độ đục NTU (0–200) và ước lượng TSS
      int raw_ntu = analogRead(PIN_POT_NTU);
      ntu = (raw_ntu / 4095.0) * 200.0;
      tss = ntu * 1.2;

      // Đọc nhiệt độ nước DS18B20
      ds18b20.requestTemperatures();
      temp = ds18b20.getTempCByIndex(0);
      if (temp == DEVICE_DISCONNECTED_C || isnan(temp)) temp = 28.0;

      // Đọc mực nước HC-SR04
      level = readWaterLevel();
    }

    // Làm tròn số
    ph     = round(ph     * 100.0) / 100.0;
    do_val = round(do_val * 100.0) / 100.0;
    ntu    = round(ntu    * 10.0)  / 10.0;
    tss    = round(tss    * 10.0)  / 10.0;
    temp   = round(temp   * 10.0)  / 10.0;
    level  = round(level  * 100.0) / 100.0;

    // Tính WQI
    float wqi = calcWQI(ph, do_val, tss, temp);
    wqi = round(wqi * 10.0) / 10.0;

    // Lưu lại cho LCD
    last_ph    = ph;
    last_do    = do_val;
    last_ntu   = ntu;
    last_tss   = tss;
    last_temp  = temp;
    last_level = level;
    last_wqi   = wqi;

    // Cập nhật đèn LED + Buzzer theo WQI
    updateLEDandBuzzer(wqi, level);

    // Đóng gói JSON
    StaticJsonDocument<300> doc;
    doc["tram_id"] = 1;
    doc["ph"]      = ph;
    doc["do"]      = do_val;
    doc["ntu"]     = ntu;
    doc["tss"]     = tss;
    doc["temp"]    = temp;
    doc["level"]   = level;
    doc["wqi"]     = wqi;

    char buffer[300];
    serializeJson(doc, buffer);

    // Gửi MQTT
    client.publish(topic_data, buffer);

    char str_val[16];
    dtostrf(ph,     4, 2, str_val); client.publish((String(topic_base) + "ph").c_str(),    str_val);
    dtostrf(do_val, 4, 2, str_val); client.publish((String(topic_base) + "do").c_str(),    str_val);
    dtostrf(tss,    4, 1, str_val); client.publish((String(topic_base) + "tss").c_str(),   str_val);
    dtostrf(temp,   4, 1, str_val); client.publish((String(topic_base) + "temp").c_str(),  str_val);
    dtostrf(level,  4, 2, str_val); client.publish((String(topic_base) + "level").c_str(), str_val);
    dtostrf(wqi,    4, 1, str_val); client.publish((String(topic_base) + "wqi").c_str(),   str_val);

    // In Serial Monitor
    Serial.println("\n---------------------------------------------");
    Serial.print("[TX] MQTT → "); Serial.println(topic_data);
    Serial.print("     pH: ");   Serial.print(ph);
    Serial.print(" | DO: ");     Serial.print(do_val); Serial.print(" mg/L");
    Serial.print(" | NTU: ");    Serial.print(ntu);
    Serial.print(" | TSS: ");    Serial.print(tss); Serial.println(" mg/L");
    Serial.print("     Nhiệt độ: "); Serial.print(temp); Serial.print(" °C");
    Serial.print(" | Mực nước: "); Serial.print(level); Serial.print(" m");
    Serial.print(" | WQI: ");    Serial.println(wqi);
    Serial.print("     Trạng thái: "); Serial.print(last_status);
    Serial.print(" | Buzzer lvl: "); Serial.print(buzzerLevel);
    Serial.print(" | Chế độ: "); Serial.println(serial_override ? "MANUAL" : "AUTO");
    Serial.println("---------------------------------------------");
  }
}
