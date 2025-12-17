#include "mqtt.h"

// WiFi Client and MQTT Client instances
WiFiClientSecure wifiClient;
PubSubClient mqttClient(wifiClient);

// Get MQTT client instance
PubSubClient& getMQTTClient() {
    return mqttClient;
}

// Subscribe to a single topic
bool subscribeTopic(const char* topic) {
    if (!mqttClient.connected()) {
        Serial.println("[📨 MQTT] Không thể đăng ký: Client chưa kết nối");
        return false;
    }
    
    if (mqttClient.subscribe(topic)) {
        Serial.print("[✅ MQTT] Đã đăng ký nhận topic: ");
        Serial.println(topic);
        return true;
    } else {
        Serial.print("[❌ MQTT] Không thể đăng ký topic: ");
        Serial.println(topic);
        return false;
    }
}

// Subscribe to multiple topics
bool subscribeMultipleTopics(const char* topics[], int topicCount) {
    bool allSuccess = true;
    for (int i = 0; i < topicCount; i++) {
        if (!subscribeTopic(topics[i])) {
            allSuccess = false;
        }
        delay(100); // Small delay between subscriptions
    }
    return allSuccess;
}

// Publish a message to a topic
void publishMessage(const char* topic, const char* message) {
    if (!mqttClient.connected()) {
        Serial.println("[📨 MQTT] Không thể gửi: Client chưa kết nối");
        return;
    }
    
    if (mqttClient.publish(topic, message)) {
        Serial.print("[✅ MQTT] Đã gửi tin nhắn tới topic: ");
        Serial.println(topic);
    } else {
        Serial.print("[❌ MQTT] Không thể gửi tin nhắn tới topic: ");
        Serial.println(topic);
    }
}

// Message handler callback
void handleMessage(char* topic, byte* payload, unsigned int length) {
    Serial.println("\n╔════════════════════════════════════════════════════════════╗");
    Serial.println("║              NHẬN TIN NHẮN MQTT MỚI                        ║");
    Serial.println("╠════════════════════════════════════════════════════════════╣");
    Serial.print("║ 📨 Topic: ");
    Serial.println(topic);
    Serial.print("║ 📏 Độ dài: ");
    Serial.print(length);
    Serial.println(" bytes");
    
    // Convert payload to string
    char message[length + 1];
    memcpy(message, payload, length);
    message[length] = '\0';
    
    Serial.print("║ 💬 Nội dung: ");
    Serial.println(message);
    
    // Parse JSON message
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, message);
    
    if (error) {
        Serial.print("║ ❌ Lỗi phân tích JSON: ");
        Serial.println(error.c_str());
        Serial.println("╚════════════════════════════════════════════════════════════╝\n");
        return;
    }
    
    // Handle different message types based on your application logic
    if (doc["event_type"].is<const char*>()) {
        const char* eventType = doc["event_type"];
        Serial.print("║ 🎯 Loại sự kiện: ");
        Serial.println(eventType);
        
        // Add your custom event handling logic here
        if (strcmp(eventType, "status") == 0) {
            Serial.println("║ ℹ️  Xử lý sự kiện TRẠNG THÁI");
            // Handle status event
        } else if (strcmp(eventType, "command") == 0) {
            Serial.println("║ ⚙️  Xử lý sự kiện LỆNH ĐIỀU KHIỂN");
            // Handle command event
        } else {
            Serial.print("║ ⚠️  Loại sự kiện không xác định: ");
            Serial.println(eventType);
        }
    } else {
        Serial.println("║ ℹ️  Không tìm thấy loại sự kiện trong tin nhắn");
    }
    
    Serial.println("╚════════════════════════════════════════════════════════════╝\n");
}

// Connect to AWS IoT Core
bool connectToAWSIoT() {
    Serial.println("\n╔════════════════════════════════════════════════════════════╗");
    Serial.println("║            KẾT NỐI TỚI AWS IoT CORE                        ║");
    Serial.println("╠════════════════════════════════════════════════════════════╣");
    
    // Configure WiFiClientSecure with AWS certificates
    wifiClient.setCACert(AWS_CERT_CA_ESP32);
    wifiClient.setCertificate(AWS_CERT_CRT_ESP32);
    wifiClient.setPrivateKey(AWS_CERT_PRIVATE_ESP32);
    
    // Configure MQTT client
    mqttClient.setServer(AWS_IOT_ENDPOINT_ESP32, 8883);
    mqttClient.setCallback(handleMessage);
    mqttClient.setBufferSize(512); // Increase buffer size for larger messages
    
    Serial.println("║ 🔐 Đang kết nối tới AWS IoT...");
    Serial.print("║ 🌐 Endpoint: ");
    Serial.println(AWS_IOT_ENDPOINT_ESP32);
    Serial.print("║ 📱 Tên thiết bị: ");
    Serial.println(THINGNAME_ESP32);
    
    // Attempt to connect with retry logic
    int retryCount = 0;
    const int maxRetries = 30;
    
    Serial.print("║ 🔄 Đang thử kết nối");
    while (!mqttClient.connect(THINGNAME_ESP32) && retryCount < maxRetries) {
        Serial.print(".");
        retryCount++;
        delay(1000);
    }
    
    if (!mqttClient.connected()) {
        Serial.println("\n║ ❌ Hết thời gian kết nối!");
        Serial.print("║ ⚠️  Trạng thái kết nối: ");
        Serial.println(mqttClient.state());
        Serial.println("╚════════════════════════════════════════════════════════════╝");
        return false;
    }
    
    Serial.println("\n║ ✅ Đã kết nối tới AWS IoT thành công!");
    mqttClient.setKeepAlive(60); // Keep-alive interval in seconds
    Serial.println("╚════════════════════════════════════════════════════════════╝");
    
    return true;
}

// Reconnect to AWS IoT if disconnected
void reconnectAWSIoT() {
    while (!mqttClient.connected()) {
        Serial.print("[🔄 MQTT] Đang thử kết nối lại...");
        
        if (mqttClient.connect(THINGNAME_ESP32)) {
            Serial.println(" Đã kết nối!");
        } else {
            Serial.print(" Thất bại, mã lỗi=");
            Serial.print(mqttClient.state());
            Serial.println(" - Thử lại sau 5 giây...");
            delay(5000);
        }
    }
}

// MQTT loop - must be called regularly in main loop
void mqttLoop() {
    if (!mqttClient.connected()) {
        Serial.println("[⚠️  MQTT] Client bị ngắt kết nối, đang thử kết nối lại...");
        reconnectAWSIoT();
    }
    mqttClient.loop();
}

// Check if client is connected
bool isClientConnected() {
    return mqttClient.connected();
}