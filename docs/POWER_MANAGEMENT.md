# Quản Lý Năng Lượng - Deep Sleep Mode

## 📋 Tổng quan

Hệ thống ESP32 hoạt động theo chế độ **Autonomous Sensor Cycle** với Deep Sleep để tối ưu hóa năng lượng:

- **Active Time**: ~3 giây (đọc cảm biến + gửi dữ liệu)
- **Sleep Time**: 300 giây (5 phút)
- **Duty Cycle**: ~1% (tiết kiệm 99% năng lượng)

## 🔋 Các Chế Độ Sleep

| Chế độ | Tiêu thụ | Thành phần hoạt động | Thời gian thức |
|--------|----------|---------------------|----------------|
| **Modem Sleep** | 3-20 mA | CPU chạy, tắt Wi-Fi | < 1 ms |
| **Light Sleep** | 0.8-2 mA | CPU dừng, RTC & RAM giữ | vài ms |
| **Deep Sleep** | 10-150 μA | RTC timer hoạt động | 100-300 ms |
| **Hibernation** | < 5 μA | RTC RTC_MEM giữ | 300-500 ms |

**Dự án này sử dụng: Deep Sleep Mode**

## 🔄 Autonomous Sensor Cycle

### Quy trình hoạt động:

```
1. RTC Timer đánh thức ESP32
   ↓
2. Khởi động Wi-Fi, kết nối AWS IoT Core
   ↓
3. Bật cảm biến DHT11 và đọc dữ liệu (T, H)
   ↓
4. Gửi dữ liệu qua MQTT (topic: iot/esp32/dht11)
   ↓
5. Log thời gian hoạt động và năng lượng
   ↓
6. Vào Deep Sleep đến chu kỳ kế tiếp (5 phút)
   ↓
[Quay lại bước 1]
```

## 📊 Công Thức Duty Cycle

```
DutyCycle = (t_active / (t_active + t_sleep)) × 100%
```

**Ví dụ:**
- Active: 3000 ms (3 giây)
- Sleep: 300000 ms (300 giây)
- Duty Cycle = 3000 / (3000 + 300000) × 100% = **0.99%**

## ⚡ Ước Tính Năng Lượng

### Tiêu thụ điện năng:

**Active Mode (3 giây):**
- WiFi + CPU + MQTT: ~160-260 mA
- Năng lượng: ~0.22 mAh (260 mA × 3s / 3600)

**Deep Sleep (297 giây):**
- RTC Timer: ~10-150 μA (trung bình 80 μA)
- Năng lượng: ~0.0066 mAh (80 μA × 297s / 3600)

**Tổng năng lượng mỗi chu kỳ:**
- 0.22 + 0.0066 = **0.227 mAh / chu kỳ**

**Tuổi thọ pin (ví dụ với pin 2000 mAh):**
```
Thời gian = 2000 mAh / (0.227 mAh × 12 chu kỳ/giờ × 24 giờ/ngày)
          = 2000 / 65.4
          ≈ 30.6 ngày
```

## 📁 Cấu Trúc Thư Viện

### 1. DHT Sensor (`lib/dht_sensor/`)

Giả lập cảm biến DHT11 với dữ liệu nhiệt độ và độ ẩm.

```cpp
#include "dht_sensor.h"

void setup() {
    dhtInit();
    DHTData data = dhtRead();
    
    Serial.print("Temperature: ");
    Serial.println(data.temperature);
    Serial.print("Humidity: ");
    Serial.println(data.humidity);
}
```

### 2. Power Manager (`lib/power_manager/`)

Quản lý Deep Sleep và thống kê năng lượng.

```cpp
#include "power_manager.h"

void setup() {
    powerManagerInit();           // Khởi tạo
    printPowerStats();            // In thống kê
    
    // ... làm việc ...
    
    enterDeepSleep(300);          // Sleep 5 phút
}
```

**RTC Memory**: Dữ liệu được lưu qua Deep Sleep
- `bootCount`: Số lần khởi động
- `totalCycles`: Tổng số chu kỳ
- `totalActiveTimeMs`: Tổng thời gian hoạt động

### 3. System (`lib/system/`)

Điều phối toàn bộ autonomous cycle.

## ⚙️ Cấu Hình

### Thay đổi chu kỳ Sleep:

Chỉnh sửa trong `lib/power_manager/power_manager.h`:

```cpp
#define SLEEP_INTERVAL_SEC 300      // 5 phút (mặc định)
```

**Các giá trị khuyến nghị:**
- Test mode: 30 giây
- Normal mode: 300 giây (5 phút)
- Low power mode: 600 giây (10 phút)
- Ultra low power: 3600 giây (1 giờ)

### Thay đổi MQTT Topics:

Chỉnh sửa trong `lib/system/system.cpp`:

```cpp
const char* DHT_TOPIC = "iot/esp32/dht11";
const char* STATUS_TOPIC = "iot/esp32/status";
```

## 📊 Format Dữ Liệu Gửi Lên AWS IoT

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

### Topic: `iot/esp32/status`

```json
{
  "device": "EmbeddedOS",
  "status": "active",
  "cycle": 5
}
```

## 🖥️ Serial Monitor Output

Khi hệ thống chạy, bạn sẽ thấy:

```
╔════════════════════════════════════════════════════════╗
║        ESP32 AUTONOMOUS SENSOR SYSTEM v1.0             ║
║        Deep Sleep + DHT11 + AWS IoT Core               ║
╚════════════════════════════════════════════════════════╝

=== Power Manager Initialized ===
Boot Count: 1
Wakeup Reason: Power-on reset or other
=================================

[STEP 1/6] Power Manager Initialization
[STEP 2/6] DHT11 Sensor Initialization
[STEP 3/6] WiFi Connection
[STEP 4/6] AWS IoT Core Connection
[STEP 5/6] Reading DHT11 Sensor Data
[STEP 6/6] Publishing Data to AWS IoT Core

╔═══════════════════════════════════════════════════╗
║          POWER & ENERGY STATISTICS                ║
╠═══════════════════════════════════════════════════╣
║ Boot Count:           1 times
║ Total Cycles:         0 cycles
║ Current Active Time:  2847 ms
║ Sleep Interval:       300 s
║ Current Duty Cycle:   0.94 %
╚═══════════════════════════════════════════════════╝

╔═══════════════════════════════════════════════════╗
║            ENTERING DEEP SLEEP MODE               ║
╠═══════════════════════════════════════════════════╣
║ Sleep Duration:       300 s
║ Next Wakeup in:       5.0 minutes
║ Active Time This Cycle: 2847 ms
╠═══════════════════════════════════════════════════╣
║ Power Consumption Estimates:                      ║
║ - Active Mode:    ~160-260 mA                     ║
║ - Deep Sleep:     ~10-150 μA                      ║
║ - Energy Saved:   ~99% of time in deep sleep     ║
╚═══════════════════════════════════════════════════╝
```

## 🧪 Test Deep Sleep

### Test với chu kỳ ngắn (30 giây):

1. Mở `lib/power_manager/power_manager.h`
2. Thay đổi:
```cpp
#define SLEEP_INTERVAL_SEC 30  // Test mode: 30 giây
```
3. Build và upload
4. Mở Serial Monitor (115200 baud)
5. Quan sát ESP32 thức dậy mỗi 30 giây

## 🔍 Debug

### Kiểm tra RTC Memory:

RTC Memory sẽ giữ dữ liệu qua Deep Sleep. Các biến với `RTC_DATA_ATTR` sẽ không bị reset.

### Kiểm tra Wakeup Reason:

Xem lý do ESP32 thức dậy:
- `RTC Timer`: Thức dậy theo lịch (bình thường)
- `Power-on reset`: Lần đầu khởi động hoặc nhấn nút Reset

### Vấn đề thường gặp:

**ESP32 không vào Deep Sleep:**
- Kiểm tra `esp_deep_sleep_start()` có được gọi
- Đảm bảo không có loop vô tận trước khi sleep

**RTC Memory bị mất:**
- Nếu nhấn nút Reset, RTC Memory sẽ bị xóa
- Chỉ Deep Sleep mới giữ được RTC Memory

**Thời gian không chính xác:**
- RTC Timer có thể sai lệch ±5% do nhiệt độ
- Sử dụng NTP để đồng bộ thời gian nếu cần chính xác

## 📚 Tài Liệu Tham Khảo

- [ESP32 Sleep Modes](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/sleep_modes.html)
- [ESP32 Low Power Solutions](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/low-power-mode.html)
- [RTC Memory](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/mem_alloc.html)

## 💡 Tips Tiết Kiệm Năng Lượng

1. **Tắt WiFi ngay sau khi gửi xong dữ liệu**
2. **Sử dụng MQTT QoS 0** (nhanh nhất, không cần ACK)
3. **Giảm power WiFi** nếu router gần
4. **Tối ưu chu kỳ đọc cảm biến** (5-10 phút là hợp lý)
5. **Sử dụng Static IP** (giảm thời gian kết nối WiFi)

---

**Lưu ý**: Dự án này sử dụng **giả lập DHT11**. Để sử dụng cảm biến thật, thay thế thư viện `dht_sensor` bằng thư viện DHT thực tế (DHTesp, Adafruit DHT, etc.).

