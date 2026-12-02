#pragma once
inline int g_ota_confirms = 0;
inline void otaConfirmRunning() { g_ota_confirms++; }
