#include "system.h"
#include <WiFi.h>
#include "mqtt.h"
#include "wifi_connect.h"
#include "dht_sensor.h"
#include "power_manager.h"

// Cấu hình MQTT Topics
const char* DHT_TOPIC = "iot/esp32/dht11";          // Topic gửi dữ liệu DHT11
const char* STATUS_TOPIC = "iot/esp32/status";      // Topic gửi trạng thái
const char* COMMAND_TOPIC = "iot/esp32/command";    // Topic nhận lệnh

const char* SUBSCRIBE_TOPICS[] = {
    COMMAND_TOPIC
};
const int TOPIC_COUNT = 1;

// Biến theo dõi thời gian
static uint32_t cycleStartTime = 0;

void systemInit() {
    Serial.begin(115200);
    delay(1000);
    
    cycleStartTime = millis();
    
    Serial.println("\n╔════════════════════════════════════════════════════════════════════╗");
    Serial.println("║          HỆ THỐNG CẢM BIẾN TỰ ĐỘNG ESP32 - Phiên bản 1.0         ║");
    Serial.println("║            Deep Sleep + DHT11 + AWS IoT Core + MQTT               ║");
    Serial.println("╚════════════════════════════════════════════════════════════════════╝");
    
    // Bước 1: Khởi tạo Power Manager và in thống kê
    Serial.println("\n[BƯỚC 1/6] 🔋 Khởi tạo Bộ Quản Lý Năng Lượng");
    powerManagerInit();
    
    // Bước 2: Khởi tạo DHT11 Sensor
    Serial.println("[BƯỚC 2/6] 🌡️  Khởi tạo Cảm Biến DHT11");
    dhtInit();
    
    // Bước 3: Kết nối WiFi
    Serial.println("\n[BƯỚC 3/6] 📶 Kết Nối WiFi");
    wifiConnect();
    
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[❌ LỖI] Không thể kết nối WiFi!");
        Serial.println("[⚠️  HÀNH ĐỘNG] Vào Deep Sleep để thử lại...");
        enterDeepSleep(SLEEP_INTERVAL_SEC);
        return;
    }
    
    Serial.println("[✅ WIFI] Kết nối thành công!");
    Serial.print("║ 🌐 Địa chỉ IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("║ 📡 Cường độ tín hiệu (RSSI): ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    
    // Bước 4: Kết nối AWS IoT Core
    Serial.println("\n[BƯỚC 4/6] ☁️  Kết Nối AWS IoT Core");
    if (!connectToAWSIoT()) {
        Serial.println("[❌ LỖI] Không thể kết nối AWS IoT!");
        Serial.println("[⚠️  HÀNH ĐỘNG] Vào Deep Sleep để thử lại...");
        WiFi.disconnect(true);
        enterDeepSleep(SLEEP_INTERVAL_SEC);
        return;
    }
    
    Serial.println("[✅ AWS IoT] Kết nối thành công!");
    
    // Subscribe tới command topic
    Serial.println("[📨 MQTT] Đăng ký nhận lệnh từ các topic...");
    subscribeMultipleTopics(SUBSCRIBE_TOPICS, TOPIC_COUNT);
    
    // Bước 5: Đọc dữ liệu cảm biến DHT11
    Serial.println("\n[BƯỚC 5/6] 📊 Đọc Dữ Liệu Cảm Biến DHT11");
    DHTData sensorData = dhtRead();
    
    if (!isDHTDataValid(sensorData)) {
        Serial.println("[❌ LỖI] Dữ liệu cảm biến không hợp lệ!");
        Serial.println("[⚠️  HÀNH ĐỘNG] Vào Deep Sleep để thử lại...");
        WiFi.disconnect(true);
        enterDeepSleep(SLEEP_INTERVAL_SEC);
        return;
    }
    
    // Bước 6: Gửi dữ liệu lên AWS IoT Core
    Serial.println("\n[BƯỚC 6/6] 📤 Gửi Dữ Liệu Lên AWS IoT Core");
    
    // Tạo JSON message với dữ liệu DHT11 (tiếng Anh cho AWS)
    uint32_t activeTime = millis() - cycleStartTime;
    PowerStats stats = getPowerStats();
    
    // Tính toán tuổi thọ pin với pin 3000mAh (mặc định)
    float batteryLife = calculateBatteryLife(activeTime, SLEEP_INTERVAL_SEC * 1000, 3000.0);
    
    String payload = "{";
    payload += "\"deviceId\":\"" + String(THINGNAME_ESP32) + "\",";
    payload += "\"timestamp\":" + String(millis()) + ",";
    payload += "\"bootCount\":" + String(stats.bootCount) + ",";
    payload += "\"temperature\":" + String(sensorData.temperature, 1) + ",";
    payload += "\"humidity\":" + String(sensorData.humidity, 1) + ",";
    payload += "\"activeTimeMs\":" + String(activeTime) + ",";
    payload += "\"rssi\":" + String(WiFi.RSSI()) + ",";
    payload += "\"freeMemory\":" + String(ESP.getFreeHeap()) + ",";
    payload += "\"dutyCycle\":" + String(calculateDutyCycle(activeTime, SLEEP_INTERVAL_SEC * 1000), 3) + ",";
    payload += "\"currentActive\":" + String(CURRENT_ACTIVE_AVG_MA, 1) + ",";
    payload += "\"currentSleep\":" + String(CURRENT_DEEP_SLEEP_UA, 1) + ",";
    payload += "\"energyConsumed\":" + String(calculateEstimatedEnergy(activeTime, SLEEP_INTERVAL_SEC * 1000), 4) + ",";
    payload += "\"energySaved\":" + String(calculateEnergySaved(activeTime, SLEEP_INTERVAL_SEC * 1000), 4) + ",";
    payload += "\"batteryLifeEstimate\":" + String(batteryLife, 1);
    payload += "}";
    
    Serial.println("[📨 MQTT] Nội dung gói tin:");
    Serial.println(payload);
    
    publishMessage(DHT_TOPIC, payload.c_str());
    
    // Gửi status message
    String statusMsg = "{\"deviceId\":\"" + String(THINGNAME_ESP32) + "\",\"status\":\"active\",\"cycle\":" + String(stats.bootCount) + "}";
    publishMessage(STATUS_TOPIC, statusMsg.c_str());
    
    // Chờ MQTT gửi xong
    delay(500);
    mqttLoop();
    
    Serial.println("\n[✅ THÀNH CÔNG] Tất cả nhiệm vụ đã hoàn thành!");
    
    // In thống kê năng lượng
    printPowerStats();
    
    Serial.println("════════════════════════════════════════════════════════════════════");
    Serial.println("           ✅ CHU KỲ TỰ ĐỘNG HOÀN THÀNH THÀNH CÔNG ✅              ");
    Serial.println("════════════════════════════════════════════════════════════════════\n");
}

void systemUpdate() {
    // Trong chế độ Tự Động, sau khi hoàn thành setup, ESP32 sẽ vào Deep Sleep
    // Loop này chỉ chạy một lần rồi sleep
    
    Serial.println("[🔄 HỆ THỐNG] Chuẩn bị vào Deep Sleep...");
    
    // Ngắt kết nối WiFi để tiết kiệm năng lượng
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    
    Serial.println("[📶 WiFi] Đã ngắt kết nối để tiết kiệm năng lượng");
    
    // Vào Deep Sleep với RTC Timer
    enterDeepSleep(SLEEP_INTERVAL_SEC);
    
    // Code sau dòng này sẽ không bao giờ chạy vì ESP32 đã vào Deep Sleep
}