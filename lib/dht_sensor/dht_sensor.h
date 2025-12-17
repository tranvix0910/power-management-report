#ifndef DHT_SENSOR_H
#define DHT_SENSOR_H

#include <Arduino.h>

// Cấu trúc dữ liệu DHT11
struct DHTData {
    float temperature;  // Nhiệt độ (°C)
    float humidity;     // Độ ẩm (%)
    bool valid;         // Dữ liệu hợp lệ
};

// Khởi tạo cảm biến DHT11
void dhtInit();

// Đọc dữ liệu từ DHT11 (giả lập)
DHTData dhtRead();

// Kiểm tra dữ liệu có hợp lệ không
bool isDHTDataValid(DHTData data);

#endif // DHT_SENSOR_H

