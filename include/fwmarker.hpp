#pragma once
// Reconnaît un firmware de la balance dans un flux d'octets reçu par morceaux
// (envoi du fichier depuis le portail) : il doit contenir kFwMarker, chaîne
// présente dans tous les firmwares depuis la 0.2 (format du client id MQTT).
// Code pur, sans Arduino : testé sur PC (tools/fwmarker_test.cpp).
#include <cstddef>
#include <cstdint>
#include <cstring>

static const char kFwMarker[] = "espscale-%04X%08X";

struct FwMarkerScan {
    size_t matched = 0;
    bool   found = false;

    // Correct parce que kFwMarker n'a aucun préfixe qui soit aussi un suffixe :
    // sur un écart, seul le caractère courant peut recommencer une correspondance.
    void feed(const uint8_t* p, size_t n) {
        const size_t len = sizeof(kFwMarker) - 1;
        for (size_t i = 0; i < n && !found; i++) {
            if (p[i] == (uint8_t)kFwMarker[matched]) matched++;
            else matched = (p[i] == (uint8_t)kFwMarker[0]) ? 1 : 0;
            if (matched == len) found = true;
        }
    }
};
