#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include <Arduino.h>
#include <esp_sleep.h>

// Cấu hình thời gian (giây)
#define SLEEP_INTERVAL_SEC 300      // 5 phút = 300 giây
#define ACTIVE_TIME_ESTIMATE_MS 3000 // Ước tính thời gian hoạt động: 3 giây

// Hằng số tiêu thụ điện (từ ESP32 datasheet)
extern const float CURRENT_WIFI_TX_MA;
extern const float CURRENT_WIFI_RX_MA;
extern const float CURRENT_MODEM_SLEEP_MA;
extern const float CURRENT_LIGHT_SLEEP_MA;
extern const float CURRENT_DEEP_SLEEP_UA;
extern const float CURRENT_ACTIVE_AVG_MA;

// Cấu trúc thông tin năng lượng
struct PowerStats {
    uint32_t bootCount;           // Số lần khởi động
    uint32_t totalActiveTimeMs;   // Tổng thời gian hoạt động (ms)
    uint32_t lastActiveTimeMs;    // Thời gian hoạt động lần trước (ms)
    float dutyCycle;              // Duty cycle (%)
    uint64_t totalCycles;         // Tổng số chu kỳ
    float estimatedActiveCurrentMa;   // Dòng điện ước tính khi active (mA)
    float estimatedSleepCurrentUa;    // Dòng điện ước tính khi sleep (μA)
    float estimatedEnergyMah;         // Năng lượng tiêu thụ ước tính (mAh)
    float energySavedPercent;         // Phần trăm năng lượng tiết kiệm được
    float energyWithoutSleep;         // Năng lượng nếu không dùng sleep (mAh)
};

// Khởi tạo power manager
void powerManagerInit();

// Lấy thống kê năng lượng
PowerStats getPowerStats();

// Tính toán Duty Cycle
float calculateDutyCycle(uint32_t activeMs, uint32_t sleepMs);

// Tính toán năng lượng tiêu thụ ước tính
float calculateEstimatedEnergy(uint32_t activeMs, uint32_t sleepMs);

// Tính năng lượng tiết kiệm được so với không sleep
float calculateEnergySaved(uint32_t activeMs, uint32_t sleepMs);

// Tính toán tuổi thọ pin ước tính (ngày) với dung lượng pin cụ thể
float calculateBatteryLife(uint32_t activeMs, uint32_t sleepMs, float batteryCapacityMah);

// Lấy dòng điện ước tính theo trạng thái
float getEstimatedCurrent();

// Vào Deep Sleep
void enterDeepSleep(uint32_t sleepTimeSec);

// Lấy lý do thức dậy
String getWakeupReason();

// In thông tin năng lượng
void printPowerStats();

// Cập nhật thời gian hoạt động
void updateActiveTime(uint32_t activeMs);

#endif // POWER_MANAGER_H

