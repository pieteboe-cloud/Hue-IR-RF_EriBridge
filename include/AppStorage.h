#pragma once
#include <Arduino.h>
#include <nvs.h>
#include <nvs_flash.h>
#include "PhilipsLampLib.h"

class AppStorage {
public:
    static bool begin();
    static bool saveLamps(const PhilipsLampLib& hue);
    static bool loadLamps(PhilipsLampLib& hue);
    static bool saveHSV(const uint8_t hsv[3]);
    static bool loadHSV(uint8_t hsv[3]);
};