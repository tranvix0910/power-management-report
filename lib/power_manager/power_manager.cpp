#include "power_manager.h"

// RTC Memory để lưu trữ dữ liệu qua Deep Sleep
RTC_DATA_ATTR uint32_t bootCount = 0;
RTC_DATA_ATTR uint64_t totalCycles = 0;
RTC_DATA_ATTR uint32_t totalActiveTimeMs = 0;
RTC_DATA_ATTR float totalEnergySavedMah = 0.0;

// Biến tạm thời
static uint32_t lastActiveTimeMs = 0;
static uint32_t cycleStartTime = 0;

// Hằng số tiêu thụ điện (từ ESP32 datasheet)
// Có thể hiệu chỉnh dựa trên đo thực tế
const float CURRENT_WIFI_TX_MA = 240.0;      // WiFi transmit
const float CURRENT_WIFI_RX_MA = 100.0;      // WiFi receive  
const float CURRENT_MODEM_SLEEP_MA = 15.0;   // Modem sleep
const float CURRENT_LIGHT_SLEEP_MA = 0.8;    // Light sleep
const float CURRENT_DEEP_SLEEP_UA = 10.0;    // Deep sleep (μA)
const float CURRENT_ACTIVE_AVG_MA = 160.0;   // Average active (CPU + WiFi)

void powerManagerInit() {
    bootCount++;
    cycleStartTime = millis();
    
    Serial.println("\n╔══════════════════════════════════════════════════════════════╗");
    Serial.println("║          KHỞI TẠO BỘ QUẢN LÝ NĂNG LƯỢNG                     ║");
    Serial.println("╠══════════════════════════════════════════════════════════════╣");
    Serial.print("║ Số lần khởi động:       ");
    Serial.print(bootCount);
    Serial.println(" lần");
    
    // In lý do thức dậy
    Serial.print("║ Lý do thức dậy:         ");
    Serial.println(getWakeupReason());
    
    // Cấu hình RTC Timer cho Deep Sleep
    esp_sleep_enable_timer_wakeup(SLEEP_INTERVAL_SEC * 1000000ULL); // Chuyển sang microseconds
    
    Serial.print("║ Chu kỳ sleep được cài:  ");
    Serial.print(SLEEP_INTERVAL_SEC);
    Serial.println(" giây");
    Serial.println("╚══════════════════════════════════════════════════════════════╝\n");
}

PowerStats getPowerStats() {
    PowerStats stats;
    stats.bootCount = bootCount;
    stats.totalActiveTimeMs = totalActiveTimeMs;
    stats.lastActiveTimeMs = lastActiveTimeMs;
    stats.totalCycles = totalCycles;
    
    // Tính Duty Cycle tổng thể
    uint32_t totalSleepTimeMs = (totalCycles > 0) ? (totalCycles * SLEEP_INTERVAL_SEC * 1000) : 0;
    stats.dutyCycle = calculateDutyCycle(totalActiveTimeMs, totalSleepTimeMs);
    
    // Tính toán năng lượng ước tính
    stats.estimatedActiveCurrentMa = CURRENT_ACTIVE_AVG_MA;
    stats.estimatedSleepCurrentUa = CURRENT_DEEP_SLEEP_UA;
    stats.estimatedEnergyMah = calculateEstimatedEnergy(totalActiveTimeMs, totalSleepTimeMs);
    
    // Tính năng lượng tiết kiệm được
    stats.energyWithoutSleep = (totalActiveTimeMs + totalSleepTimeMs) / 3600000.0 * CURRENT_ACTIVE_AVG_MA;
    if (stats.energyWithoutSleep > 0) {
        stats.energySavedPercent = ((stats.energyWithoutSleep - stats.estimatedEnergyMah) / stats.energyWithoutSleep) * 100.0;
    } else {
        stats.energySavedPercent = 0.0;
    }
    
    return stats;
}

float calculateDutyCycle(uint32_t activeMs, uint32_t sleepMs) {
    if (activeMs == 0 && sleepMs == 0) return 0.0;
    
    uint32_t totalMs = activeMs + sleepMs;
    float dutyCycle = ((float)activeMs / (float)totalMs) * 100.0;
    
    return dutyCycle;
}

float calculateEstimatedEnergy(uint32_t activeMs, uint32_t sleepMs) {
    // Năng lượng active (mAh) = current (mA) × time (h)
    float activeHours = activeMs / 3600000.0;  // ms to hours
    float activeEnergy = CURRENT_ACTIVE_AVG_MA * activeHours;
    
    // Năng lượng sleep (mAh) = current (μA) × time (h) / 1000
    float sleepHours = sleepMs / 3600000.0;    // ms to hours
    float sleepEnergy = (CURRENT_DEEP_SLEEP_UA / 1000.0) * sleepHours;
    
    return activeEnergy + sleepEnergy;
}

float getEstimatedCurrent() {
    // Trả về dòng điện ước tính hiện tại
    // Nếu đang active, trả về active current
    return CURRENT_ACTIVE_AVG_MA;
}

float calculateEnergySaved(uint32_t activeMs, uint32_t sleepMs) {
    // Năng lượng khi KHÔNG dùng sleep mode (active suốt)
    float totalTimeHours = (activeMs + sleepMs) / 3600000.0;
    float energyWithoutSleep = CURRENT_ACTIVE_AVG_MA * totalTimeHours;
    
    // Năng lượng khi CÓ dùng sleep mode
    float energyWithSleep = calculateEstimatedEnergy(activeMs, sleepMs);
    
    // Năng lượng tiết kiệm được
    return energyWithoutSleep - energyWithSleep;
}

float calculateBatteryLife(uint32_t activeMs, uint32_t sleepMs, float batteryCapacityMah) {
    // Tính năng lượng tiêu thụ cho một chu kỳ
    float energyPerCycle = calculateEstimatedEnergy(activeMs, sleepMs);
    
    // Tính số chu kỳ mỗi ngày (86400 giây = 1 ngày)
    float cycleTimeSec = (activeMs + sleepMs) / 1000.0;
    float cyclesPerDay = 86400.0 / cycleTimeSec;
    
    // Năng lượng tiêu thụ mỗi ngày
    float energyPerDay = energyPerCycle * cyclesPerDay;
    
    // Tuổi thọ pin (ngày) = dung lượng pin / năng lượng mỗi ngày
    // Nhân với 0.8 để tính hiệu suất thực tế của pin
    if (energyPerDay > 0) {
        return (batteryCapacityMah * 0.8) / energyPerDay;
    }
    return 0.0;
}

String getWakeupReason() {
    esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
    
    switch(wakeup_reason) {
        case ESP_SLEEP_WAKEUP_EXT0:
            return "Tín hiệu ngoại vi RTC_IO";
        case ESP_SLEEP_WAKEUP_EXT1:
            return "Tín hiệu ngoại vi RTC_CNTL";
        case ESP_SLEEP_WAKEUP_TIMER:
            return "RTC Timer (Định thời)";
        case ESP_SLEEP_WAKEUP_TOUCHPAD:
            return "Cảm ứng Touchpad";
        case ESP_SLEEP_WAKEUP_ULP:
            return "Chương trình ULP";
        default:
            return "Khởi động nguồn lần đầu";
    }
}

void updateActiveTime(uint32_t activeMs) {
    lastActiveTimeMs = activeMs;
    totalActiveTimeMs += activeMs;
    totalCycles++;
}

void printPowerStats() {
    PowerStats stats = getPowerStats();
    uint32_t currentActiveMs = millis() - cycleStartTime;
    float currentDutyCycle = calculateDutyCycle(currentActiveMs, SLEEP_INTERVAL_SEC * 1000);
    float currentEnergy = calculateEstimatedEnergy(currentActiveMs, SLEEP_INTERVAL_SEC * 1000);
    float currentEnergyWithoutSleep = (currentActiveMs + SLEEP_INTERVAL_SEC * 1000) / 3600000.0 * CURRENT_ACTIVE_AVG_MA;
    float currentEnergySaved = currentEnergyWithoutSleep - currentEnergy;
    float currentEnergySavedPercent = (currentEnergySaved / currentEnergyWithoutSleep) * 100.0;
    
    Serial.println("\n╔════════════════════════════════════════════════════════════════════╗");
    Serial.println("║              THỐNG KÊ NĂNG LƯỢNG & HIỆU SUẤT HỆ THỐNG             ║");
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    Serial.println("║                    THÔNG TIN CHU KỲ HOẠT ĐỘNG                     ║");
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    
    Serial.print("║ 📊 Số lần khởi động:              ");
    Serial.print(stats.bootCount);
    Serial.println(" lần");
    
    Serial.print("║ 🔄 Tổng số chu kỳ hoàn thành:     ");
    Serial.print(stats.totalCycles);
    Serial.println(" chu kỳ");
    
    Serial.print("║ ⏱️  Thời gian active chu kỳ này:  ");
    Serial.print(currentActiveMs);
    Serial.print(" ms (");
    Serial.print(currentActiveMs / 1000.0, 2);
    Serial.println(" giây)");
    
    Serial.print("║ ⏰ Tổng thời gian active tích lũy: ");
    Serial.print(stats.totalActiveTimeMs / 1000.0, 2);
    Serial.print(" giây (");
    Serial.print(stats.totalActiveTimeMs / 60000.0, 2);
    Serial.println(" phút)");
    
    Serial.print("║ 😴 Khoảng sleep được cài đặt:     ");
    Serial.print(SLEEP_INTERVAL_SEC);
    Serial.print(" giây (");
    Serial.print(SLEEP_INTERVAL_SEC / 60.0, 1);
    Serial.println(" phút)");
    
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    Serial.println("║                      DUTY CYCLE ANALYSIS                           ║");
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    
    Serial.print("║ 📈 Duty Cycle chu kỳ hiện tại:    ");
    Serial.print(currentDutyCycle, 3);
    Serial.print(" % (");
    if (currentDutyCycle < 1.0) Serial.print("⭐ RẤT TỐT");
    else if (currentDutyCycle < 2.0) Serial.print("✅ TỐT");
    else Serial.print("⚠️  CẦN TỐI ƯU");
    Serial.println(")");
    
    if (stats.totalCycles > 0) {
        Serial.print("║ 📊 Duty Cycle trung bình tổng thể: ");
        Serial.print(stats.dutyCycle, 3);
        Serial.println(" %");
    }
    
    Serial.println("║                                                                    ║");
    Serial.println("║ 💡 Công thức: Duty Cycle = [t_active / (t_active + t_sleep)] × 100%");
    Serial.print("║    Tính toán: ");
    Serial.print(currentActiveMs);
    Serial.print(" / (");
    Serial.print(currentActiveMs);
    Serial.print(" + ");
    Serial.print(SLEEP_INTERVAL_SEC * 1000);
    Serial.print(") × 100% = ");
    Serial.print(currentDutyCycle, 3);
    Serial.println("%");
    
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    Serial.println("║              THÔNG SỐ DÒNG ĐIỆN TIÊU THỤ (Từ Datasheet)           ║");
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    
    Serial.print("║ 🔋 Active Mode (CPU + WiFi):      ");
    Serial.print(stats.estimatedActiveCurrentMa, 1);
    Serial.println(" mA");
    
    Serial.print("║ 💤 Deep Sleep Mode:               ");
    Serial.print(stats.estimatedSleepCurrentUa, 1);
    Serial.println(" μA");
    
    Serial.print("║ ⚡ Tỉ lệ tiết kiệm dòng điện:     ");
    Serial.print((stats.estimatedActiveCurrentMa * 1000) / stats.estimatedSleepCurrentUa, 0);
    Serial.println(" lần");
    
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    Serial.println("║                  NĂNG LƯỢNG TIÊU THỤ & TIẾT KIỆM                  ║");
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    
    // Thống kê chu kỳ hiện tại
    Serial.println("║ 📌 CHU KỲ HIỆN TẠI:");
    Serial.print("║    ⚡ Năng lượng với Sleep Mode:    ");
    Serial.print(currentEnergy, 4);
    Serial.println(" mAh");
    
    Serial.print("║    🔴 Năng lượng nếu KHÔNG Sleep:   ");
    Serial.print(currentEnergyWithoutSleep, 4);
    Serial.println(" mAh");
    
    Serial.print("║    💚 Năng lượng TIẾT KIỆM được:    ");
    Serial.print(currentEnergySaved, 4);
    Serial.print(" mAh (");
    Serial.print(currentEnergySavedPercent, 2);
    Serial.println("%)");
    
    Serial.println("║                                                                    ║");
    
    // Thống kê tổng thể
    if (stats.totalCycles > 0) {
        Serial.println("║ 📊 TỔNG TÍCH LŨY:");
        Serial.print("║    ⚡ Tổng năng lượng đã dùng:      ");
        Serial.print(stats.estimatedEnergyMah, 4);
        Serial.println(" mAh");
        
        Serial.print("║    🔴 Nếu KHÔNG dùng Sleep Mode:    ");
        Serial.print(stats.energyWithoutSleep, 4);
        Serial.println(" mAh");
        
        float totalSaved = stats.energyWithoutSleep - stats.estimatedEnergyMah;
        Serial.print("║    💚 Đã TIẾT KIỆM tổng cộng:       ");
        Serial.print(totalSaved, 4);
        Serial.print(" mAh (");
        Serial.print(stats.energySavedPercent, 2);
        Serial.println("%)");
    }
    
    Serial.println("║                                                                    ║");
    Serial.println("║ 💡 Công thức tính năng lượng:");
    Serial.println("║    E = (I_active × t_active) + (I_sleep × t_sleep)");
    Serial.print("║    E = (");
    Serial.print(CURRENT_ACTIVE_AVG_MA, 0);
    Serial.print("mA × ");
    Serial.print(currentActiveMs / 1000.0, 2);
    Serial.print("s) + (");
    Serial.print(CURRENT_DEEP_SLEEP_UA, 0);
    Serial.print("μA × ");
    Serial.print(SLEEP_INTERVAL_SEC);
    Serial.print("s) = ");
    Serial.print(currentEnergy, 4);
    Serial.println(" mAh");
    
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    Serial.println("║              TUỔI THỌ PIN DỰ ĐOÁN (Với Các Loại Pin)              ║");
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    
    if (stats.totalCycles > 0) {
        // Năng lượng trung bình mỗi chu kỳ
        float avgEnergyPerCycle = stats.estimatedEnergyMah / stats.totalCycles;
        
        // Số chu kỳ mỗi ngày = 86400 giây / chu kỳ
        float cyclesPerDay = 86400.0 / (SLEEP_INTERVAL_SEC + (stats.totalActiveTimeMs / stats.totalCycles / 1000.0));
        
        // Năng lượng mỗi ngày
        float energyPerDay = avgEnergyPerCycle * cyclesPerDay;
        
        // Các loại pin phổ biến
        struct {
            const char* name;
            float capacity;
        } batteries[] = {
            {"Pin 18650 Li-ion 2000mAh", 2000.0},
            {"Pin 18650 Li-ion 2500mAh", 2500.0},
            {"Pin 18650 Li-ion 3000mAh", 3000.0},
            {"Pin 18650 Li-ion 3500mAh", 3500.0},
            {"Pack pin Li-ion 5000mAh", 5000.0},
            {"Pack pin Li-ion 10000mAh", 10000.0}
        };
        
        for (int i = 0; i < 6; i++) {
            // Tính tuổi thọ (ngày) = dung lượng / năng lượng mỗi ngày
            // Nhân với 0.8 để tính đến hiệu suất thực tế
            float lifeDays = (batteries[i].capacity * 0.8) / energyPerDay;
            
            Serial.print("║ 🔋 ");
            Serial.print(batteries[i].name);
            Serial.print(": ");
            
            // Căn lề
            int spaces = 20 - strlen(batteries[i].name);
            for(int j = 0; j < spaces; j++) Serial.print(" ");
            
            if (lifeDays < 1.0) {
                Serial.print(lifeDays * 24.0, 1);
                Serial.println(" giờ");
            } else if (lifeDays < 30.0) {
                Serial.print(lifeDays, 1);
                Serial.println(" ngày");
            } else if (lifeDays < 365.0) {
                Serial.print(lifeDays / 30.0, 1);
                Serial.print(" tháng (~");
                Serial.print((int)lifeDays);
                Serial.println(" ngày)");
            } else {
                Serial.print(lifeDays / 365.0, 2);
                Serial.print(" năm (~");
                Serial.print((int)lifeDays);
                Serial.println(" ngày)");
            }
        }
        
        Serial.println("║                                                                    ║");
        Serial.print("║ 📊 Năng lượng trung bình/chu kỳ:  ");
        Serial.print(avgEnergyPerCycle, 6);
        Serial.println(" mAh");
        Serial.print("║ 🔄 Số chu kỳ ước tính/ngày:       ");
        Serial.print((int)cyclesPerDay);
        Serial.println(" chu kỳ");
        Serial.print("║ ⚡ Tiêu thụ dự kiến mỗi ngày:     ");
        Serial.print(energyPerDay, 2);
        Serial.println(" mAh/ngày");
    }
    
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    Serial.println("║                      SO SÁNH CÁC CHỂ ĐỘ SLEEP                     ║");
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    Serial.println("║ Chế độ        │ Dòng tiêu thụ │ Thành phần hoạt động              ║");
    Serial.println("║───────────────┼───────────────┼───────────────────────────────────║");
    Serial.println("║ Active        │ 160-260 mA    │ CPU + WiFi + Peripherals          ║");
    Serial.println("║ Modem Sleep   │ 3-20 mA       │ CPU chạy, tắt WiFi                ║");
    Serial.println("║ Light Sleep   │ 0.8-2 mA      │ CPU dừng, RTC & RAM giữ           ║");
    Serial.println("║ Deep Sleep ⭐ │ 10-150 μA     │ Chỉ RTC timer hoạt động           ║");
    Serial.println("║ Hibernation   │ < 5 μA        │ RTC_MEM giữ, cực kỳ tiết kiệm     ║");
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    Serial.println("║ ✅ HỆ THỐNG ĐANG SỬ DỤNG: DEEP SLEEP MODE (~10 μA)                ║");
    Serial.println("║ 🎯 MỤC TIÊU: Duty Cycle < 1% để tối đa hóa tuổi thọ pin           ║");
    Serial.println("╚════════════════════════════════════════════════════════════════════╝\n");
}

void enterDeepSleep(uint32_t sleepTimeSec) {
    // Cập nhật thời gian hoạt động trước khi sleep
    uint32_t activeMs = millis() - cycleStartTime;
    updateActiveTime(activeMs);
    
    // Tính toán tiết kiệm năng lượng
    float energySaved = calculateEnergySaved(activeMs, sleepTimeSec * 1000);
    totalEnergySavedMah += energySaved;
    
    Serial.println("\n╔════════════════════════════════════════════════════════════════════╗");
    Serial.println("║                    CHUẨN BỊ VÀO CHẾ ĐỘ DEEP SLEEP                 ║");
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    Serial.print("║ ⏰ Thời gian sleep:                ");
    Serial.print(sleepTimeSec);
    Serial.print(" giây (");
    Serial.print(sleepTimeSec / 60.0, 1);
    Serial.println(" phút)");
    
    Serial.print("║ ⏱️  Thời gian active chu kỳ này:   ");
    Serial.print(activeMs);
    Serial.print(" ms (");
    Serial.print(activeMs / 1000.0, 2);
    Serial.println(" giây)");
    
    Serial.print("║ 🔔 Sẽ thức dậy sau:                ");
    Serial.print(sleepTimeSec / 60.0, 1);
    Serial.println(" phút");
    
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    Serial.println("║                     THÔNG SỐ TIÊU THỤ ĐIỆN                        ║");
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    Serial.println("║ 🔋 Chế độ Active:      ~160-260 mA (CPU + WiFi + Peripherals)     ║");
    Serial.println("║ 💤 Chế độ Deep Sleep:  ~10-150 μA  (Chỉ RTC timer hoạt động)      ║");
    Serial.println("║                                                                    ║");
    
    float dutyCycle = calculateDutyCycle(activeMs, sleepTimeSec * 1000);
    Serial.print("║ 📊 Duty Cycle chu kỳ này:          ");
    Serial.print(dutyCycle, 3);
    Serial.println(" %");
    
    Serial.print("║ 💚 Năng lượng tiết kiệm chu kỳ này: ");
    Serial.print(energySaved, 4);
    Serial.println(" mAh");
    
    Serial.print("║ 🎯 Tổng năng lượng đã tiết kiệm:   ");
    Serial.print(totalEnergySavedMah, 4);
    Serial.println(" mAh");
    
    Serial.println("╠════════════════════════════════════════════════════════════════════╣");
    float timeSavedPercent = ((float)sleepTimeSec / (activeMs/1000.0 + sleepTimeSec)) * 100.0;
    Serial.print("║ ⚡ Tỉ lệ thời gian ở Deep Sleep:   ");
    Serial.print(timeSavedPercent, 2);
    Serial.println(" % của chu kỳ");
    
    Serial.print("║ 💡 Giảm tiêu thụ điện so với luôn active: ~");
    Serial.print(((CURRENT_ACTIVE_AVG_MA - CURRENT_DEEP_SLEEP_UA/1000.0) / CURRENT_ACTIVE_AVG_MA) * 100.0, 1);
    Serial.println(" %");
    
    Serial.println("╚════════════════════════════════════════════════════════════════════╝");
    Serial.println("\n💤 Đang vào Deep Sleep Mode...\n");
    
    Serial.flush(); // Đảm bảo tất cả dữ liệu đã được gửi qua Serial
    delay(100);
    
    // Vào Deep Sleep
    esp_deep_sleep_start();
}

