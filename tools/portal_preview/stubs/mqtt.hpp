#pragma once
#include <cstdint>
// Réglables par tools/portal_test.cpp
inline bool g_mqtt_ok = true, g_mqtt_refused = false;
inline bool mqttTestConnection(const char*, uint16_t, const char*, const char*) { return g_mqtt_ok; }
inline bool mqttAuthRefused() { return g_mqtt_refused; }
