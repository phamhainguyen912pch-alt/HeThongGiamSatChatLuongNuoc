# 🌊 EIGHT — Hệ Thống Giám Sát Chất Lượng Nước Sông, Hồ

**Đề tài 51 – Nhóm 08 | GVHD: ThS. Đinh Huy Hoàng | Môn: Internet of Things**

Hệ thống IoT giám sát chất lượng nước sông, hồ theo thời gian thực, so sánh tự động với **QCVN 08:2023/BTNMT** và tính toán chỉ số **WQI (Water Quality Index)** bằng phương pháp nội suy tuyến tính + q_min Gate.

**Stack:** `ESP32 Wokwi` → `MQTT HiveMQ` → `Python Flask` → `SSE` → `SQLite WAL` → `Chart.js`

> **v2.0** — Nâng cấp Full Hardware: LED 3 màu, Buzzer, 3 nút nhấn vật lý, LCD 16x2 I2C, DS18B20 chống nước, LED WiFi/MQTT

---

## 📁 Cấu trúc dự án

```
demo/
├── app.py               # Backend Flask: MQTT, WQI, cảnh báo, API, SSE, CSV export
├── sketch.ino           # Firmware C++ ESP32 v2.0 (LED, Buzzer, Button, LCD, DS18B20)
├── diagram.json         # Sơ đồ kết nối phần cứng Wokwi v2.0 (Full Hardware)
├── libraries.txt        # Thư viện Arduino cần cài (đã cập nhật v2.0)
├── test_system.py       # Bộ kiểm thử tự động 9 bài — chạy: python test_system.py
├── run_server.bat       # Script 1-click khởi chạy server Windows
├── water_monitoring.db  # SQLite WAL: bảng tram, do_luong, canh_bao
├── templates/
│   └── index.html       # Web Dashboard EIGHT (SSE realtime, Chart.js, WQI Breakdown)
└── README.md
```

---

## 🚀 Khởi chạy hệ thống

### Cách 1: 1-Click (Khuyên dùng khi demo)
Double-click file **`run_server.bat`** → chờ console hiện `http://localhost:5000` → mở trình duyệt.

### Cách 2: Terminal
```powershell
cd "d:\Năm 4\IoT\demo"
python app.py
```
Mở trình duyệt: **http://localhost:5000**

### Kiểm thử nhanh trước demo
```powershell
python test_system.py   # Phải đạt 9/9 PASS
```

---

## 🔌 Mô phỏng ESP32 trên Wokwi

1. Truy cập **https://wokwi.com** → Đăng nhập → New Project → ESP32 (Arduino)
2. Dán nội dung `sketch.ino` vào tab **sketch.ino**
3. Dán nội dung `diagram.json` vào tab **diagram.json**
4. Thêm thư viện (tab **libraries.txt**):
   ```
   PubSubClient
   OneWire
   DallasTemperature
   ArduinoJson
   LiquidCrystal I2C
   ```
5. Nhấn **▶ Play** → Mở Serial Monitor xem dữ liệu gửi mỗi 5 giây

---

## 🔘 Điều khiển hệ thống (v2.0)

### Nút nhấn vật lý (Ưu tiên — dùng ngoài thực địa)
| Nút | Màu | GPIO | Chức năng |
|---|---|---|---|
| **BTN_RESET** | ⬜ Trắng | GPIO 13 | Tắt cảnh báo (còi + LED đỏ nhấp nháy) |
| **BTN_MODE** | 🟢 Xanh | GPIO 14 | Chuyển đổi Auto (cảm biến) ↔ Manual (kịch bản) |
| **BTN_SCEN** | 🔴 Đỏ | GPIO 12 | Lần lượt kịch bản: 1→2→3→4→1 |

### Phím tắt Serial Monitor (tương thích ngược)
| Phím | Kịch bản |
|---|---|
| `1` | Nước đạt chuẩn QCVN 08 (WQI ~100) |
| `2` | Ô nhiễm axit (pH = 4.1) |
| `3` | Mưa lũ nước đục (TSS > 100, Mực nước 2.85m) |
| `4` | Xả thải nhiệt (Nhiệt độ 38.5°C) |
| `0` | Quay lại đọc từ núm biến trở xoay (Auto) |

---

## 💡 Hệ thống đèn LED (v2.0)

| LED | Màu | GPIO | Trạng thái | Ý nghĩa |
|---|---|---|---|---|
| LED_GREEN | 🟢 Xanh lá | GPIO 25 | Sáng liên tục | WQI ≥ 76 — Tốt / Rất tốt |
| LED_YELLOW | 🟡 Vàng | GPIO 26 | Sáng liên tục | WQI 51–75 — Trung bình |
| LED_RED | 🔴 Đỏ | GPIO 27 | Sáng liên tục | WQI 26–50 — O nhiễm |
| LED_RED | 🔴 Đỏ | GPIO 27 | Nhấp nháy 2Hz | WQI ≤ 25 hoặc Lũ > 2.5m — Khẩn cấp |
| LED_WIFI | 🔵 Xanh dương | GPIO 2 | Sáng / Nhấp nháy | WiFi OK / Đang kết nối |
| LED_MQTT | 🟠 Cam | GPIO 15 | Sáng / Tắt | MQTT OK / Mất kết nối |

---

## 🔊 Hệ thống Buzzer cảnh báo (v2.0)

| Mức | GPIO | Âm thanh | Kích hoạt khi |
|---|---|---|---|
| **0 — Tắt** | GPIO 33 | Im lặng | WQI ≥ 76, bình thường |
| **1 — Nhẹ** | GPIO 33 | Bíp 1 lần / 30 giây | WQI 51–75 (Trung bình) hoặc Cạn < 0.5m |
| **2 — Cảnh báo** | GPIO 33 | Bíp 2 lần / 5 giây | WQI 26–50 (Ô nhiễm) |
| **3 — Khẩn cấp** | GPIO 33 | Hú liên tục | WQI ≤ 25 (Ô nhiễm nặng) hoặc Lũ > 2.5m |

---

## 📟 LCD 16x2 I2C — Màn hình hiển thị tại chỗ (v2.0)

Hiển thị luân phiên mỗi 3 giây:

| Trang | Nội dung |
|---|---|
| **Trang 1** | pH, DO, NTU, WQI |
| **Trang 2** | Nhiệt độ nước (°C), Mực nước (m) |
| **Trang 3** | Trạng thái chất lượng nước |
| **Trang 4** | Chế độ vận hành + Kịch bản / Cảnh báo (nếu có) |

---

## 🔌 Sơ đồ GPIO tổng hợp (v2.0)

```
ESP32 DevKit v1
════════════════════════════════════════
CẢM BIẾN:
  GPIO 34 ← Biến trở pH (ADC 12-bit)
  GPIO 35 ← Biến trở DO (ADC 12-bit)
  GPIO 32 ← Biến trở NTU (ADC 12-bit)
  GPIO  4 ← DS18B20 (1-Wire, 4.7kΩ pull-up → 3V3)
  GPIO  5 → HC-SR04 TRIG (OUTPUT)
  GPIO 18 ← HC-SR04 ECHO (INPUT)

HIỂN THỊ / CẢNH BÁO:
  GPIO 25 → LED Xanh lá (WQI Tốt)       [+220Ω → GND]
  GPIO 26 → LED Vàng    (WQI Trung bình) [+220Ω → GND]
  GPIO 27 → LED Đỏ      (WQI Xấu / Lũ)  [+220Ω → GND]
  GPIO  2 → LED Xanh dương (WiFi OK)     [+220Ω → GND]
  GPIO 15 → LED Cam     (MQTT OK)        [+220Ω → GND]
  GPIO 33 → Buzzer (Active Buzzer)

NÚT NHẤN (INPUT_PULLUP — Active LOW):
  GPIO 13 ← BTN_RESET  (Nút TRẮNG → GND)
  GPIO 14 ← BTN_MODE   (Nút XANH  → GND)
  GPIO 12 ← BTN_SCEN   (Nút ĐỎ   → GND)

LCD I2C 16x2:
  GPIO 21 ← SDA
  GPIO 22 ← SCL
  VCC: VIN (5V) | GND: GND
════════════════════════════════════════
Nguồn: 3V3 cho cảm biến + LED | VIN(5V) cho HC-SR04, Buzzer, LCD
```

---

## 📊 Quy chuẩn & Ngưỡng cảnh báo (QCVN 08:2023/BTNMT)

| Chỉ tiêu | Ngưỡng Sông | Ngưỡng Hồ | Cảm biến |
|---|---|---|---|
| **pH** | 6.0 – 8.5 | 6.0 – 8.5 | Biến trở GPIO 34 (0–14) |
| **DO** | ≥ 5.0 mg/L | ≥ 5.0 mg/L | Biến trở GPIO 35 (0–10 mg/L) |
| **TSS** | ≤ 100 mg/L | ≤ 15 mg/L | Biến trở GPIO 32 (0–200 NTU × 1.2) |
| **Nhiệt độ** | 24 – 32 °C | 24 – 32 °C | **DS18B20** GPIO 4 (chống nước) |
| **Mực nước** | 0.5 – 2.5 m | 0.5 – 2.5 m | HC-SR04 GPIO 5/18 |

---

## 🧮 Thuật toán WQI — 3 bước

```
Bước 1 — Nội suy tuyến tính:
  q_pH, q_DO, q_TSS, q_Temp ∈ [0, 100]

Bước 2 — Tổng hợp trọng số:
  WQI_raw = 0.35×q_DO + 0.30×q_pH + 0.25×q_TSS + 0.10×q_Temp

Bước 3 — q_min Gate (Nguyên lý yếu tố giới hạn):
  q_min = min(q_pH, q_DO, q_TSS, q_Temp)
  • q_min = 0   → WQI = 0
  • q_min < 20  → WQI = min(raw, q_min + 5)
  • q_min < 45  → WQI = min(raw, q_min + 15)
  • Còn lại     → WQI = WQI_raw
```

| WQI | Mức chất lượng | LED | Buzzer |
|---|---|---|---|
| 91 – 100 | Rất tốt | 🟢 Xanh sáng | Tắt |
| 76 – 90 | Tốt | 🟢 Xanh sáng | Tắt |
| 51 – 75 | Trung bình | 🟡 Vàng sáng | Bíp nhẹ |
| 26 – 50 | Kém | 🔴 Đỏ sáng | Bíp cảnh báo |
| 10 – 25 | Rất kém | 🔴 Đỏ nhấp nháy | Hú liên tục |
| 0 – 9 | Ô nhiễm nặng | 🔴 Đỏ nhấp nháy | Hú liên tục |

---

## 📦 Thư viện Arduino cần cài (v2.0)

```
PubSubClient        # MQTT client
OneWire             # Giao thức 1-Wire cho DS18B20
DallasTemperature   # Đọc nhiệt độ DS18B20
ArduinoJson         # Đóng gói dữ liệu JSON
LiquidCrystal I2C   # Điều khiển LCD 16x2 qua I2C
```

> **Lưu ý:** `DHT sensor library` và `Adafruit Unified Sensor` **không còn cần thiết** từ v2.0 (đã thay bằng DS18B20).

---

## 🗂️ Changelog

| Phiên bản | Thay đổi |
|---|---|
| **v1.0** | Mạch cơ bản: 3 biến trở + DHT22 + HC-SR04 |
| **v2.0** | Full Hardware: LED 3 màu + Buzzer + 3 nút nhấn + LCD I2C + DS18B20 |
