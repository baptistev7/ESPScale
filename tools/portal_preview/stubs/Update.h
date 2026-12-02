#pragma once
// Bouchon de la bibliothèque Update : enregistre ce que le portail lui demande.
#include "Arduino.h"
#define UPDATE_SIZE_UNKNOWN 0xFFFFFFFF
#define U_FLASH 0
struct UpdateStub {
    bool began = false, ended = false, aborted = false, end_ok = true;
    size_t written = 0;
    bool begin(size_t = UPDATE_SIZE_UNKNOWN, int = U_FLASH) { began = true; return true; }
    size_t write(uint8_t*, size_t n) { written += n; return n; }
    bool end(bool) { ended = true; return end_ok; }
    void abort() { aborted = true; }
    const char* errorString() { return "stub"; }
};
inline UpdateStub Update;
