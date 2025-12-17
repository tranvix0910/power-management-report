#include "dht_sensor.h"

// Hằng số giả lập
#define DHT_MIN_TEMP 20.0
#define DHT_MAX_TEMP 35.0
#define DHT_MIN_HUMIDITY 40.0
#define DHT_MAX_HUMIDITY 90.0

// Biến lưu giá trị trước đó để tạo sự biến đổi tự nhiên
static float lastTemp = 25.0;
static float lastHumidity = 60.0;

void dhtInit() {
    Serial.println("[🌡️  DHT11] Khởi tạo cảm biến (chế độ giả lập)");
    // Khởi tạo random seed
    randomSeed(analogRead(0) + esp_random());
}

DHTData dhtRead() {
    DHTData data;
    
    Serial.println("[🌡️  DHT11] Đang đọc dữ liệu cảm biến...");
    
    // Giả lập thời gian đọc cảm biến (DHT11 thực tế mất ~250ms)
    delay(250);
    
    // Tạo giá trị nhiệt độ với sự biến đổi nhỏ (+/- 2°C)
    float tempChange = (random(-200, 200)) / 100.0; // -2.0 to +2.0
    lastTemp += tempChange;
    
    // Giới hạn trong khoảng hợp lệ
    if (lastTemp < DHT_MIN_TEMP) lastTemp = DHT_MIN_TEMP;
    if (lastTemp > DHT_MAX_TEMP) lastTemp = DHT_MAX_TEMP;
    
    // Tạo giá trị độ ẩm với sự biến đổi nhỏ (+/- 5%)
    float humidityChange = (random(-500, 500)) / 100.0; // -5.0 to +5.0
    lastHumidity += humidityChange;
    
    // Giới hạn trong khoảng hợp lệ
    if (lastHumidity < DHT_MIN_HUMIDITY) lastHumidity = DHT_MIN_HUMIDITY;
    if (lastHumidity > DHT_MAX_HUMIDITY) lastHumidity = DHT_MAX_HUMIDITY;
    
    // Làm tròn 1 chữ số thập phân (DHT11 có độ chính xác thấp)
    data.temperature = round(lastTemp * 10) / 10.0;
    data.humidity = round(lastHumidity * 10) / 10.0;
    data.valid = true;
    
    Serial.print("[✅ DHT11] Nhiệt độ: ");
    Serial.print(data.temperature);
    Serial.println(" °C");
    Serial.print("[✅ DHT11] Độ ẩm: ");
    Serial.print(data.humidity);
    Serial.println(" %");
    
    return data;
}

bool isDHTDataValid(DHTData data) {
    if (!data.valid) return false;
    
    // Kiểm tra nhiệt độ trong khoảng hợp lệ của DHT11 (0-50°C)
    if (data.temperature < 0 || data.temperature > 50) return false;
    
    // Kiểm tra độ ẩm trong khoảng hợp lệ của DHT11 (20-90%)
    if (data.humidity < 20 || data.humidity > 90) return false;
    
    return true;
}

