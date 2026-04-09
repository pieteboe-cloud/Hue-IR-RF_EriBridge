#include "AppStorage.h"

bool AppStorage::begin() {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        err = nvs_flash_init();
    }
    return err == ESP_OK;
}

bool AppStorage::saveLamps(const PhilipsLampLib& hue) {
    struct {
        uint8_t version = 1;
        uint8_t count;
        uint8_t lamps[MAX_LAMPS][8];
    } blob;

    blob.count = hue.countLamps();
    for (int i = 0; i < blob.count; i++) {
        memcpy(blob.lamps[i], hue.lamps[i], 8);
    }

    nvs_handle_t h;
    if (nvs_open("lamps", NVS_READWRITE, &h) != ESP_OK) return false;

    esp_err_t err = nvs_set_blob(h, "list", &blob, sizeof(blob));
    if (err == ESP_OK) err = nvs_commit(h);

    nvs_close(h);
    return err == ESP_OK;
}

bool AppStorage::loadLamps(PhilipsLampLib& hue) {
    struct {
        uint8_t version;
        uint8_t count;
        uint8_t lamps[MAX_LAMPS][8];
    } blob;

    size_t len = sizeof(blob);

    nvs_handle_t h;
    esp_err_t err_open = nvs_open("lamps", NVS_READONLY, &h);
    if (err_open != ESP_OK) {
        // 4357 (0x1105) is ESP_ERR_NVS_NOT_FOUND, which is normal on first boot
        if (err_open != ESP_ERR_NVS_NOT_FOUND) {
            Serial.printf("NVS Open Error: 0x%X\n", err_open);
        }
        return false;
    }

    esp_err_t err = nvs_get_blob(h, "list", &blob, &len);
    nvs_close(h);

    if (err != ESP_OK) return false;
    if (blob.version != 1) return false;

    hue.reset();
    for (int i = 0; i < blob.count; i++) {
        hue.addLamp(blob.lamps[i]);
    }

    return true;
}

bool AppStorage::saveHSV(const uint8_t hsv[3]) {
    struct {
        uint8_t version = 1;
        uint8_t hsv[3];
    } blob;

    memcpy(blob.hsv, hsv, 3);

    nvs_handle_t h;
    if (nvs_open("state", NVS_READWRITE, &h) != ESP_OK) return false;

    esp_err_t err = nvs_set_blob(h, "hsv", &blob, sizeof(blob));
    if (err == ESP_OK) err = nvs_commit(h);

    nvs_close(h);
    return err == ESP_OK;
}

bool AppStorage::loadHSV(uint8_t hsv[3]) {
    struct {
        uint8_t version;
        uint8_t hsv[3];
    } blob;

    size_t len = sizeof(blob);

    nvs_handle_t h;
    if (nvs_open("state", NVS_READONLY, &h) != ESP_OK) return false;

    esp_err_t err = nvs_get_blob(h, "hsv", &blob, &len);
    nvs_close(h);

    if (err != ESP_OK) return false;
    if (blob.version != 1) return false;

    memcpy(hsv, blob.hsv, 3);
    return true;
}