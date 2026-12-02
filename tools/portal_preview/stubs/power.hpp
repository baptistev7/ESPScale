#pragma once
#include <cstdint>
inline uint8_t g_batt_pct = 82;   // réglable par les tests
inline uint8_t getBatteryPercentage() { return g_batt_pct; }
inline float readBatteryVoltage() { return 4.02f; }
inline bool isCharging() { return false; }
inline bool readRefillButton() { return false; }
