#pragma once
#include <Arduino.h>
#include <SPI.h>

#define MAX_LAMPS 12   // or whatever you use
#define CMD_HSV 0x00   // Based on common LC1 protocol implementations
#define CMD_ON  0x01
#define CMD_OFF 0x02
#define LC_TRANSMIT_REPEATS 10 // Number of times to send each packet for reliability

class PhilipsLampLib {
public:
    uint8_t lamps[MAX_LAMPS][8];
    Stream* _debugStream; // Add this member to store the debug stream
    int lampCount;
    uint8_t _serialNum;   // Packet sequence counter
    uint8_t _csPin;

    PhilipsLampLib();
    bool begin(uint8_t csPin = 5); // Default VSPI CS on ESP32

    void reset();
    int countLamps() const;
    void addLamp(const uint8_t addr[8]);

    bool lampExists(const uint8_t addr[8]) const;
    bool listenRaw(uint8_t* outPacket);   // must be implemented using CC2500 RX
    void listening(uint8_t ms, void (*cb)(uint8_t* data));

    void setDebugStream(Stream* s);
    void setLamps(uint8_t cmd, uint8_t h, uint8_t s, uint8_t v);

private:
    void sendRawPacket(uint8_t* data, uint8_t len);
    void writeReg(uint8_t reg, uint8_t val);
    uint8_t readReg(uint8_t reg);
    void strobe(uint8_t cmd);
    void initCC2500();
    void setChannel(uint8_t ch);
};