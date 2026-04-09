#include <Arduino.h>
#include "PhilipsLampLib.h"
#include "AppStorage.h"

#define BTN_FLASH 0    // ESP32 DevKit flash button

PhilipsLampLib hue;

// HSV state
uint8_t current_hsv[3] = {0, 0, 0};
uint16_t save_wait_counter = 0;
bool needs_save = false;
volatile bool saving = false;

unsigned long lastRandomChange = 0;
const unsigned long RANDOM_CHANGE_INTERVAL = 5000; // Change every 5 seconds

// Forward declarations
void learnLamps();
void restoreState();
void deferredSaveLoop();

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println();
    Serial.println("=== ESP32 LivingColors Bridge Booting ===");

    // Initialize NVS storage
    if (!AppStorage::begin()) {
        Serial.println("ERROR: Failed to initialize NVS storage!");
    } else {
        Serial.println("Storage initialized.");
    }

    pinMode(BTN_FLASH, INPUT_PULLUP);

    hue.setDebugStream(&Serial);
    if (!hue.begin(5)) { // Use GPIO 5 as CS
        Serial.println("ERROR: CC2500 radio not found! Check wiring.");
    } else {
        Serial.println("CC2500 radio initialized.");
    }
    
    hue.reset();

    // Try loading lamps from storage
    if (AppStorage::loadLamps(hue)) {
        Serial.printf("Loaded %d lamps from storage.\n", hue.countLamps());
    } else {
        Serial.println("No lamps found in storage. Initializing with known hardware addresses...");
        
        uint8_t knownLamps[6][8] = {
            {0xB0, 0x56, 0x86, 0x01, 0x6D, 0x92, 0xE5, 0x0C},
            {0x04, 0x11, 0x68, 0x2E, 0x6D, 0x92, 0xE5, 0x0C},
            {0x94, 0x4B, 0x2D, 0x30, 0x6D, 0x92, 0xE5, 0x0C},
            {0x47, 0xCA, 0x0E, 0x09, 0x6D, 0x92, 0xE5, 0x0C},
            {0x5B, 0xC8, 0x15, 0x63, 0x6D, 0x92, 0xE5, 0x0C},
            {0xD3, 0x06, 0x8E, 0x43, 0x6D, 0x92, 0xE5, 0x0C} 
        };

        for (int i = 0; i < 6; i++) {
            hue.addLamp(knownLamps[i]);
        }

        AppStorage::saveLamps(hue);
    }

    Serial.printf("Active lamps: %d\n", hue.countLamps());

    // Restore last HSV state
    restoreState();
}

void loop() {
    // 1. Listen for RF packets from remote
    hue.listening(1, [](uint8_t* data) {
        if (!saving) {
            current_hsv[0] = data[12];
            current_hsv[1] = data[13];
            current_hsv[2] = data[14];
            save_wait_counter = 0;
            needs_save = true;
        }
    });

    // 2. Flash button triggers learning mode
    if (digitalRead(BTN_FLASH) == LOW) {
        Serial.println("Flash button pressed → entering learning mode...");
        learnLamps();
        AppStorage::saveLamps(hue);
        delay(500);
    }

    // 3. Deferred HSV save
    deferredSaveLoop();

    // 4. Random lamp control (for testing/fun)
    if (millis() - lastRandomChange > RANDOM_CHANGE_INTERVAL) {
        if (hue.countLamps() > 0) { // Only attempt if lamps are known
            // Generate random HSV values
            // Hue: 0-255 (full color spectrum)
            // Saturation: 100-255 (mostly saturated colors for vibrancy)
            // Value: 100-255 (visible brightness)
            uint8_t randH = random(256); 
            uint8_t randS = random(100, 256); 
            uint8_t randV = random(100, 256); 
            hue.setLamps(CMD_ON, randH, randS, randV);
            Serial.printf("Randomizing lamps to H:%d S:%d V:%d\n", randH, randS, randV);
        }
        lastRandomChange = millis();
    }

    delay(10);
}

// ------------------------------------------------------------
// LEARNING MODE
// ------------------------------------------------------------
void learnLamps() {
    Serial.println();
    Serial.println("=== LEARNING MODE ===");
    Serial.println("Press ANY button on the LivingColors remote.");
    Serial.println("Listening for lamp addresses for 10 seconds...");

    uint32_t start = millis();
    uint8_t packet[32];

    while (millis() - start < 10000) {
        if (hue.listenRaw(packet)) {
            // Validate LivingColors protocol: Length >= 14 and Fixed Byte at index 9 is 0x11
            if (packet[0] < 14 || packet[9] != 0x11) {
                continue; 
            }

            uint8_t lampAddr[8];
            memcpy(lampAddr, &packet[1], 8); // Address starts at packet[1] after length byte

            if (!hue.lampExists(lampAddr)) {
                hue.addLamp(lampAddr);

                Serial.print("Learned lamp: ");
                for (int i = 0; i < 8; i++) Serial.printf("%02X ", lampAddr[i]);
                Serial.println();
            }
        }
        delay(1);
    }

    Serial.printf("Learning complete. Total lamps: %d\n", hue.countLamps());
    Serial.println("==========================================");
}

// ------------------------------------------------------------
// RESTORE LAST HSV STATE
// ------------------------------------------------------------
void restoreState() {
    if (AppStorage::loadHSV(current_hsv)) {
        Serial.printf("Restored HSV: H=%d S=%d V=%d\n",
                      current_hsv[0], current_hsv[1], current_hsv[2]);

        if (current_hsv[2] > 0 && hue.countLamps() > 0) {
            hue.setLamps(1, current_hsv[0], current_hsv[1], current_hsv[2]);
            Serial.println("Restored previous lamp state.");
        }
    } else {
        Serial.println("No saved HSV state found.");
    }
}

// ------------------------------------------------------------
// DEFERRED SAVE LOGIC
// ------------------------------------------------------------
void deferredSaveLoop() {
    if (needs_save) {
        save_wait_counter++;

        if (save_wait_counter > 500) { // ~5 seconds
            saving = true;

            if (AppStorage::saveHSV(current_hsv)) {
                Serial.println("Auto-saved HSV state.");
            } else {
                Serial.println("ERROR: Failed to save HSV state.");
            }

            saving = false;
            needs_save = false;
            save_wait_counter = 0;
        }
    }
}
