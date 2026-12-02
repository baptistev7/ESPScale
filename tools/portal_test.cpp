// Test PC des gestionnaires « Tester » et « Enregistrer » du portail :
//   g++ -std=gnu++17 -DFW_VERSION='"test"' -Itools/portal_preview/stubs -Iinclude tools/portal_test.cpp -o /tmp/pt && /tmp/pt
#define main preview_main   // on réutilise les bouchons du banc d'aperçu
#include "portal_preview/portal_preview.cpp"
#undef main
#include <cassert>
#include <algorithm>

static void form(const char* user, const char* pass, const char* server = "broker") {
    g_server.args = {{"t", "reglages"}, {"wifi_ssid", "net"}, {"wifi_pass", ""},
        {"mqtt_server", server}, {"mqtt_port", "1883"}, {"mqtt_base", "scale"},
        {"mqtt_form", "1"}, {"mqtt_auth", "on"}, {"mqtt_user", user}, {"mqtt_pass", pass}};
}
static bool pageHas(const char* s) {
    return std::string(g_server.body.v).find(s) != std::string::npos;
}

// Envoie `data` au gestionnaire de mise à jour, par morceaux comme WebServer.
static void upload(const std::string& data, bool abort_midway = false, bool image_ok = true) {
    Update = UpdateStub();
    Update.end_ok = image_ok;
    ESP.restarts = 0;
    HTTPUpload& up = g_server.upload();
    up.status = UPLOAD_FILE_START; up.filename = "firmware.bin"; handleUpdateUpload();
    for (size_t i = 0; i < data.size(); i += sizeof(up.buf)) {
        up.status = UPLOAD_FILE_WRITE;
        up.currentSize = std::min(sizeof(up.buf), data.size() - i);
        memcpy(up.buf, data.data() + i, up.currentSize);
        handleUpdateUpload();
        if (abort_midway) { up.status = UPLOAD_FILE_ABORTED; handleUpdateUpload(); break; }
    }
    if (abort_midway) return;   // comme WebServer : pas de réponse après un abandon
    up.status = UPLOAD_FILE_END; up.totalSize = data.size(); handleUpdateUpload();
    g_server.args = {};
    handleUpdateDone();
}

int main() {
    snprintf(s_set.wifi_ssid, sizeof(s_set.wifi_ssid), "net");
    snprintf(s_set.mqtt_server, sizeof(s_set.mqtt_server), "broker");
    snprintf(s_set.mqtt_base, sizeof(s_set.mqtt_base), "scale");
    s_set.mqtt_port = 1883;
    WiFi.st = WL_CONNECTED;

    // « Tester » puis « Enregistrer » champ vide : le mot de passe saisi est gardé
    form("balance", "typed-1"); handleTest(); assert(g_saves == 0);
    form("balance", "");        handleSave();
    assert(g_saves == 1 && !strcmp(g_saved.mqtt_pass, "typed-1"));
    // La page rechargée garde la saisie, sans jamais renvoyer le mot de passe
    form("autre", "typed-2"); handleTest();
    g_server.args = {{"t", "reglages"}}; handleRoot();
    assert(pageHas("value='autre'") && !pageHas("typed-2"));
    // Identifiants refusés : « Tester » le dit, « Enregistrer » n'écrit rien
    g_mqtt_ok = false; g_mqtt_refused = true;
    form("balance", "faux"); handleTest(); assert(pageHas("identifiants refus"));
    handleSave(); assert(g_saves == 1 && pageHas("identifiants refus"));
    // Broker injoignable (pas un refus) : enregistré quand même
    g_mqtt_refused = false;
    form("balance", "typed-3"); handleSave();
    assert(g_saves == 2 && !strcmp(g_saved.mqtt_pass, "typed-3"));

    // Autre broker sans ressaisir le mot de passe : refusé, rien ne part
    g_mqtt_ok = true;
    { const int saves = g_saves, tests = g_mqtt_tests;
      form("balance", "", "pirate.local"); handleTest();
      assert(g_mqtt_tests == tests && pageHas("ressaisir"));
      form("balance", "", "pirate.local"); handleSave();
      assert(g_saves == saves && g_mqtt_tests == tests);
      form("balance", "", "broker"); handleSave();   // même broker : mot de passe gardé
      assert(g_saves == saves + 1 && !strcmp(g_saved.mqtt_pass, "typed-3"));
      // Autre utilisateur, champ vide : le mot de passe est gardé
      form("autre-compte", ""); handleSave();
      assert(g_saves == saves + 2 && !strcmp(g_saved.mqtt_pass, "typed-3"));
      // Autre broker avec le mot de passe ressaisi : accepté
      form("balance", "neuf", "nouveau.local"); handleSave();
      assert(g_saves == saves + 3 && !strcmp(g_saved.mqtt_server, "nouveau.local")); }

    // Mise à jour : un firmware de la balance (marqueur coupé entre deux morceaux)
    std::string fw(4000, '\xE9');
    fw.replace(1430, sizeof(kFwMarker) - 1, kFwMarker);
    upload(fw);
    assert(Update.ended && !Update.aborted && ESP.restarts == 1 && pageHas("Firmware installé"));
    // Un autre fichier : refusé, rien n'est activé
    upload(std::string(4000, '\xE9'));
    assert(Update.aborted && !Update.ended && ESP.restarts == 0 && pageHas("pas un firmware"));
    // Image incomplète ou corrompue : la vérification de Update.end échoue
    upload(fw, false, false);
    assert(Update.ended && ESP.restarts == 0 && pageHas("incomplet ou corrompu"));
    // Envoi coupé
    g_buttons_on = true;
    upload(fw, true);
    assert(Update.aborted && !Update.ended && ESP.restarts == 0 && g_buttons_on);
    // Batterie faible sans chargeur : refusé avant d'écrire quoi que ce soit
    g_batt_pct = 10;
    upload(fw);
    assert(!Update.began && ESP.restarts == 0 && pageHas("Batterie trop faible"));
    g_batt_pct = 82;
    puts("portail : OK");
}
