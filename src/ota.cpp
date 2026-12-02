#include "ota.hpp"

#include <Arduino.h>
#include <esp_ota_ops.h>

// Le core Arduino valide un nouveau firmware dès son démarrage (fonction faible,
// esp32-hal-misc.c) : on reprend la main pour ne le valider qu'une fois son
// premier cycle terminé.
extern "C" bool verifyRollbackLater() { return true; }

void otaConfirmRunning() {
    const esp_partition_t* running = esp_ota_get_running_partition();
    esp_ota_img_states_t st;
    if (running && esp_ota_get_state_partition(running, &st) == ESP_OK &&
        st == ESP_OTA_IMG_PENDING_VERIFY) {
        esp_ota_mark_app_valid_cancel_rollback();
        Serial.println("[ota] nouveau firmware valide");
    }
}
