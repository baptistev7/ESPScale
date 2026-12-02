// Test PC des gestionnaires « Tester » et « Enregistrer » du portail :
//   g++ -std=gnu++17 -DFW_VERSION='"test"' -Itools/portal_preview/stubs -Iinclude tools/portal_test.cpp -o /tmp/pt && /tmp/pt
#define main preview_main   // on réutilise les bouchons du banc d'aperçu
#include "portal_preview/portal_preview.cpp"
#undef main
#include <cassert>

static void form(const char* user, const char* pass) {
    g_server.args = {{"t", "reglages"}, {"wifi_ssid", "net"}, {"wifi_pass", ""},
        {"mqtt_server", "broker"}, {"mqtt_port", "1883"}, {"mqtt_base", "scale"},
        {"mqtt_form", "1"}, {"mqtt_auth", "on"}, {"mqtt_user", user}, {"mqtt_pass", pass}};
}
static bool pageHas(const char* s) {
    return std::string(g_server.body.v).find(s) != std::string::npos;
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
    puts("portail : OK");
}
