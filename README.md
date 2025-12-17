# ESP32 Autonomous Sensor System with Deep Sleep

Hệ thống cảm biến tự động với ESP32, DHT11 (giả lập), AWS IoT Core và chế độ Deep Sleep để tối ưu năng lượng.

## 🌟 Tính Năng

- ✅ **Autonomous Sensor Cycle**: Tự động thức dậy, đọc cảm biến, gửi dữ liệu, rồi ngủ
- ✅ **Deep Sleep Mode**: Tiết kiệm ~99% năng lượng (Duty Cycle ≈ 1%)
- ✅ **DHT11 Sensor Simulation**: Giả lập nhiệt độ và độ ẩm
- ✅ **AWS IoT Core Integration**: MQTT over TLS với X.509 certificates
- ✅ **Power Statistics**: Theo dõi năng lượng, boot count, duty cycle
- ✅ **RTC Memory**: Lưu trữ dữ liệu qua Deep Sleep
- ✅ **WiFi Manager**: Cấu hình WiFi qua Web Portal

## 📊 Hiệu Suất Năng Lượng

```
Duty Cycle Formula: t_active / (t_active + t_sleep) × 100%

Cấu hình mặc định:
- Active Time:  ~3 giây (160-260 mA)
- Sleep Time:   300 giây / 5 phút (10-150 μA)
- Duty Cycle:   ≈ 0.99% 
- Energy Saved: 99% thời gian ở Deep Sleep

Tuổi thọ pin (2000 mAh): ~30 ngày
```

## 📁 Cấu Trúc Dự Án

```
embedded-os/
├── src/
│   └── main.cpp                    # Entry point
├── lib/
│   ├── system/                     # Core system logic
│   │   ├── system.h
│   │   └── system.cpp              # Autonomous cycle orchestration
│   ├── mqtt/                       # AWS IoT MQTT client
│   │   ├── mqtt.h
│   │   └── mqtt.cpp
│   ├── wifi_connect/               # WiFi manager
│   │   └── ...
│   ├── dht_sensor/                 # DHT11 sensor (simulated)
│   │   ├── dht_sensor.h
│   │   └── dht_sensor.cpp
│   ├── power_manager/              # Deep Sleep & power management
│   │   ├── power_manager.h
│   │   └── power_manager.cpp
│   ├── eeprom_manager/             # EEPROM storage
│   │   └── ...
│   └── secrets/                    # AWS certificates
│       ├── secrets_esp32.h         # YOUR CREDENTIALS (don't commit!)
│       └── secrets_esp32.h.template
├── docs/
│   └── POWER_MANAGEMENT.md         # Chi tiết về Deep Sleep
├── platformio.ini                  # PlatformIO config
├── .gitignore                      # Ignore secrets
└── README.md                       # This file
```

## 🚀 Quick Start

### 1. Cài đặt

```bash
# Clone repository
git clone <your-repo-url>
cd embedded-os

# Cài đặt PlatformIO (nếu chưa có)
pip install platformio
```

### 2. Cấu hình AWS IoT

Copy template và điền thông tin của bạn:

```bash
cp lib/secrets/secrets_esp32.h.template lib/secrets/secrets_esp32.h
```

Chỉnh sửa `lib/secrets/secrets_esp32.h`:

```cpp
#define THINGNAME_ESP32 "Your-Thing-Name"
const char AWS_IOT_ENDPOINT_ESP32[] = "xxxxx-ats.iot.region.amazonaws.com";

// Thêm certificates từ AWS IoT Console:
// - Root CA Certificate
// - Device Certificate  
// - Private Key
```

### 3. Build và Upload

```bash
# Build
pio run

# Upload
pio run --target upload

# Monitor Serial
pio device monitor --baud 115200
```

### 4. Cấu hình WiFi (lần đầu)

Khi chưa có WiFi được lưu, ESP32 sẽ tạo Access Point:

1. Kết nối WiFi: **ESP32-Config**
2. Mở trình duyệt: `http://192.168.4.1`
3. Nhập SSID và password của WiFi nhà bạn
4. Lưu → ESP32 tự động kết nối

## 🔄 Autonomous Cycle Flow

```mermaid
graph TD
    A[RTC Timer Wake Up] --> B[Power Manager Init]
    B --> C[DHT11 Sensor Init]
    C --> D[WiFi Connect]
    D --> E[AWS IoT Connect]
    E --> F[Read DHT11 Data]
    F --> G[Publish MQTT]
    G --> H[Log Power Stats]
    H --> I[Enter Deep Sleep 5 min]
    I --> A
```

### Chi tiết từng bước:

1. **RTC Timer Wake Up**: ESP32 thức dậy từ Deep Sleep
2. **Power Manager Init**: Đếm boot count, tính duty cycle
3. **DHT11 Init**: Khởi tạo cảm biến (giả lập)
4. **WiFi Connect**: Kết nối WiFi từ EEPROM
5. **AWS IoT Connect**: MQTT over TLS (port 8883)
6. **Read Sensor**: Đọc temperature & humidity
7. **Publish Data**: Gửi JSON lên topic `iot/esp32/dht11`
8. **Log Stats**: In thống kê năng lượng
9. **Deep Sleep**: Ngủ 5 phút, RTC timer đánh thức

## 📊 Dữ Liệu Gửi Lên AWS IoT

### Topic: `iot/esp32/dht11`

```json
{
  "device": "EmbeddedOS",
  "timestamp": 1234567890,
  "bootCount": 5,
  "temperature": 25.3,
  "humidity": 65.2,
  "activeTimeMs": 2847,
  "rssi": -45,
  "freeHeap": 234567,
  "dutyCycle": 0.94
}
```

## ⚙️ Cấu Hình

### Thay đổi chu kỳ Deep Sleep:

Chỉnh sửa `lib/power_manager/power_manager.h`:

```cpp
#define SLEEP_INTERVAL_SEC 300  // 5 phút (mặc định)
```

**Khuyến nghị:**
- Test: 30s
- Normal: 300s (5 phút)
- Low Power: 600s (10 phút)
- Ultra Low: 3600s (1 giờ)

### Thay đổi MQTT Topics:

Chỉnh sửa `lib/system/system.cpp`:

```cpp
const char* DHT_TOPIC = "iot/esp32/dht11";
const char* STATUS_TOPIC = "iot/esp32/status";
```

## 🖥️ Serial Monitor Example

```
╔════════════════════════════════════════════════════════╗
║        ESP32 AUTONOMOUS SENSOR SYSTEM v1.0             ║
║        Deep Sleep + DHT11 + AWS IoT Core               ║
╚════════════════════════════════════════════════════════╝

=== Power Manager Initialized ===
Boot Count: 3
Wakeup Reason: RTC Timer

[STEP 1/6] Power Manager Initialization
[STEP 2/6] DHT11 Sensor Initialization
[DHT11] Sensor initialized (simulated)
[STEP 3/6] WiFi Connection
WiFi connected successfully!
IP Address: 192.168.88.202
[STEP 4/6] AWS IoT Core Connection
[MQTT] Connected to AWS IoT successfully!
[STEP 5/6] Reading DHT11 Sensor Data
[DHT11] Temperature: 26.2 °C
[DHT11] Humidity: 62.5 %
[STEP 6/6] Publishing Data to AWS IoT Core
[MQTT] Message published to topic: iot/esp32/dht11

╔═══════════════════════════════════════════════════╗
║          POWER & ENERGY STATISTICS                ║
╠═══════════════════════════════════════════════════╣
║ Boot Count:           3 times
║ Total Cycles:         2 cycles
║ Current Active Time:  2847 ms
║ Total Active Time:    5.6 s
║ Sleep Interval:       300 s
║ Current Duty Cycle:   0.94 %
║ Overall Duty Cycle:   0.93 %
╚═══════════════════════════════════════════════════╝

╔═══════════════════════════════════════════════════╗
║            ENTERING DEEP SLEEP MODE               ║
╠═══════════════════════════════════════════════════╣
║ Sleep Duration:       300 s
║ Next Wakeup in:       5.0 minutes
║ Energy Saved:   ~99% of time in deep sleep       ║
╚═══════════════════════════════════════════════════╝
```

## 📚 API Reference

### Power Manager

```cpp
#include "power_manager.h"

void powerManagerInit();                    // Khởi tạo
PowerStats getPowerStats();                 // Lấy thống kê
void printPowerStats();                     // In thống kê
void enterDeepSleep(uint32_t seconds);      // Vào Deep Sleep
String getWakeupReason();                   // Lý do thức dậy
```

### DHT Sensor

```cpp
#include "dht_sensor.h"

void dhtInit();                             // Khởi tạo
DHTData dhtRead();                          // Đọc dữ liệu
bool isDHTDataValid(DHTData data);          // Validate
```

### MQTT

```cpp
#include "mqtt.h"

bool connectToAWSIoT();                     // Kết nối AWS IoT
void publishMessage(const char* topic, const char* msg);
bool subscribeTopic(const char* topic);
void mqttLoop();                            // Phải gọi thường xuyên
```

## 🧪 Testing

### Test với Deep Sleep ngắn (30 giây):

1. Mở `lib/power_manager/power_manager.h`
2. Đổi `SLEEP_INTERVAL_SEC` thành `30`
3. Build và upload
4. Mở Serial Monitor → Thấy ESP32 thức dậy mỗi 30s

### Test AWS IoT Connection:

Vào AWS IoT Console → Test → Subscribe to topic:

```
iot/esp32/dht11
```

Bạn sẽ thấy message mỗi 5 phút (hoặc theo chu kỳ bạn cấu hình).

## 🐛 Troubleshooting

### ESP32 không vào Deep Sleep
- Kiểm tra `enterDeepSleep()` có được gọi
- Xem Serial log có lỗi không

### RTC Memory bị mất
- Nhấn nút Reset sẽ xóa RTC Memory
- Chỉ Deep Sleep mới giữ RTC Memory

### WiFi không kết nối
- Reset WiFi config: Xóa EEPROM
- Cấu hình lại qua Web Portal

### AWS IoT không kết nối
- Kiểm tra certificates trong `secrets_esp32.h`
- Kiểm tra Thing Name và Endpoint
- Xem MQTT state code trong log

## 📖 Tài Liệu Chi Tiết

- [POWER_MANAGEMENT.md](docs/POWER_MANAGEMENT.md) - Chi tiết về Deep Sleep và quản lý năng lượng
- [ESP32 Sleep Modes](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/sleep_modes.html)
- [AWS IoT Core](https://docs.aws.amazon.com/iot/)

## 🔒 Security

**QUAN TRỌNG**: Không commit file chứa credentials lên Git!

File `.gitignore` đã được cấu hình để bỏ qua:
```
lib/secrets/secrets_esp32.h
lib/secrets/Cert/*
*.pem
*.key
```

## 📄 License

MIT License

## 👥 Contributors

- Trần Đại Vĩ

---

**Note**: Dự án này sử dụng **giả lập DHT11**. Để sử dụng cảm biến thật:
1. Thêm thư viện DHT (DHTesp hoặc Adafruit DHT)
2. Thay thế code trong `lib/dht_sensor/`
3. Kết nối DHT11 vào GPIO (ví dụ: GPIO4)

