#include "wifi.hpp"
#include "settings.hpp"

#include <cstring>

// =============================================================================
// VARIABLES STATIQUES
// =============================================================================

static bool g_wifi_initialized = false;

// Borne et canal de la dernière connexion réussie, gardés entre deux réveils :
// la connexion suivante va droit à cette borne, sans chercher sur tous les
// canaux. `tag` lie ce souvenir au SSID enregistré (et écarte une RAM RTC
// laissée par un autre firmware après une mise à jour).
struct WifiFast {
    uint32_t tag;
    int32_t  channel;
    uint8_t  bssid[6];
};
static RTC_DATA_ATTR WifiFast s_fast;

// Après l'association il reste le DHCP : 5 s couvrent les deux sur une borne
// connue ; au-delà, on refait la recherche complète.
static const uint32_t kFastTimeoutMs = 5000;

static uint32_t ssidTag(const char* ssid) {
    uint32_t h = 0x57494649u;   // "WIFI"
    for (; *ssid; ssid++) h = (h ^ (uint8_t)*ssid) * 16777619u;   // FNV-1a
    return h;
}

static uint8_t waitConnected(uint32_t timeout_ms) {
    const uint32_t start = millis();
    uint8_t status = WiFi.status();
    while (status != WL_CONNECTED && (millis() - start) < timeout_ms) {
        delay(100);
        status = WiFi.status();
        Serial.print(".");
    }
    return status;
}

// =============================================================================
// IMPLEMENTATION
// =============================================================================

bool wifiConnect(uint16_t timeout_sec) {
    if (g_wifi_initialized && WiFi.status() == WL_CONNECTED) {
        return true;
    }
    
    Serial.println("Connecting to WiFi: " + String(settingsGet().wifi_ssid));

    // Réinitialise complètement la radio après le deep sleep : esp_wifi_stop()
    // laisse parfois la pile WiFi dans un état où le scan échoue
    // (WIFI_SCAN_FAILED, code -2) et la connexion n'aboutit pas.
    // disconnect(true) ne coûte rien ici : la radio est déjà éteinte.
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    delay(100);

    // Configuration pour économie d'énergie
    // Identité réseau AVANT mode(WIFI_STA) : le core applique le hostname au
    // netif STA dans mode() (sinon il envoie son défaut "esp32-XXXXXX").
    WiFi.setHostname(WIFI_HOSTNAME);
    WiFi.mode(WIFI_STA);
    delay(100); // laisse la radio s'initialiser avant begin()

    // PAS de reconnexion auto : on se reconnecte explicitement à chaque réveil.
    // setAutoReconnect(true) fait boucler la pile WiFi en retries internes quand
    // l'AP est absent → le timeout n'est plus respecté et ça consomme ~150 mA
    // pendant des dizaines de secondes.
    WiFi.setAutoConnect(false);
    WiFi.setAutoReconnect(false);
    WiFi.setScanMethod(WIFI_FAST_SCAN);

    const Settings& s = settingsGet();
    const uint32_t tag = ssidTag(s.wifi_ssid);
    uint8_t status = WL_DISCONNECTED;

    // Borne connue : connexion directe sur son canal.
    if (s_fast.tag == tag && s_fast.channel >= 1 && s_fast.channel <= 14) {
        Serial.printf("WiFi rapide : canal %d\n", (int)s_fast.channel);
        WiFi.begin(s.wifi_ssid, s.wifi_pass, s_fast.channel, s_fast.bssid);
        status = waitConnected(kFastTimeoutMs);
        if (status != WL_CONNECTED) {
            Serial.println("\nWiFi rapide : echec, recherche complete");
            s_fast.tag = 0;
            WiFi.disconnect();
        }
    }

    // Sinon (ou en cas d'échec) : connexion au SSID, la pile cherche la borne.
    if (status != WL_CONNECTED) {
        WiFi.begin(s.wifi_ssid, s.wifi_pass);
        status = waitConnected(timeout_sec * 1000UL);
    }

    if (status == WL_CONNECTED) {
        g_wifi_initialized = true;
        s_fast.tag = tag;
        s_fast.channel = WiFi.channel();
        memcpy(s_fast.bssid, WiFi.BSSID(), sizeof(s_fast.bssid));
        Serial.println("");
        Serial.println("WiFi connected!");
        Serial.println("IP: " + WiFi.localIP().toString());
        return true;
    } else {
        Serial.println("");
        Serial.printf("WiFi connection FAILED! (status=%d)\n", status);
        return false;
    }
}

void wifiDisconnect() {
    if (!g_wifi_initialized) return;
    
    Serial.println("Disconnecting WiFi...");
    
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    
    #ifdef ESP32
    // Pour l'ESP32, on peut aussi arrêter le controller Bluetooth
    // qui partage le WiFi
    #endif
    
    g_wifi_initialized = false;
    Serial.println("WiFi disconnected and powered off.");
}

bool wifiIsConnected() {
    return (WiFi.status() == WL_CONNECTED);
}

int16_t wifiRSSI() {
    if (!g_wifi_initialized || !wifiIsConnected()) return 0;
    return (int16_t)WiFi.RSSI();
}
