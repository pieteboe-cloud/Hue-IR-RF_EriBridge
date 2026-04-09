#include "PhilipsLampLib.h"

PhilipsLampLib::PhilipsLampLib() {
    lampCount = 0;
    _serialNum = 0;
    _debugStream = nullptr; // Initialize debug stream pointer
    _csPin = 5;
}

bool PhilipsLampLib::begin(uint8_t csPin) {
    _csPin = csPin;
    pinMode(_csPin, OUTPUT);
    digitalWrite(_csPin, HIGH);
    
    SPI.begin();
    
    strobe(0x30); // SRES: Reset chip
    delay(10);
    
    initCC2500();
    return (readReg(0x31) > 0); // Check CHIPID to verify connection
}

void PhilipsLampLib::initCC2500() {
    // --- General Settings ---
    writeReg(0x00, 0x06); // IOCFG2: GDO2 output pin configuration (High-impedance)
    writeReg(0x01, 0x2E); // IOCFG1: GDO1 output pin configuration (High-impedance)
    writeReg(0x02, 0x06); // IOCFG0: GDO0 output pin configuration (High-impedance)
    writeReg(0x03, 0x00); // PKTCTRL1: Packet automation control (No address check, append status)
    writeReg(0x04, 0x55); // PKTCTRL0: Packet automation control (Variable length, CRC enabled)
    writeReg(0x05, 0xAF); // ADDR: Device address (Not used for broadcast)
    writeReg(0x06, 0x00); // CHANNR: Channel number (Default to 0, set by setChannel)
    writeReg(0x07, 0x09); // FSCTRL1: Frequency Synthesizer Control
    writeReg(0x08, 0x00); // FSCTRL0: Frequency Synthesizer Control
    writeReg(0x09, 0x5D); // FREQ2: Frequency control word, high byte (2433 MHz)
    writeReg(0x0A, 0x93); // FREQ1: Frequency control word, middle byte
    writeReg(0x0B, 0xB1); // FREQ0: Frequency control word, low byte
    writeReg(0x0C, 0x2D); // MDMCFG4: Modem configuration
    writeReg(0x0D, 0x3B); // MDMCFG3: Modem configuration
    writeReg(0x0E, 0x73); // MDMCFG2: Modem configuration (MSK, 30/32 sync word bits)
    writeReg(0x0F, 0x22); // MDMCFG1: Modem configuration
    writeReg(0x10, 0xF8); // MDMCFG0: Modem configuration
    writeReg(0x11, 0x01); // DEVIATN: Modem deviation setting
    writeReg(0x12, 0x07); // MCSM2: Main Radio Control State Machine (RX_TIMEOUT=7)
    writeReg(0x13, 0x30); // MCSM1: Main Radio Control State Machine (CCA, Stay in RX after packet)
    writeReg(0x14, 0x18); // MCSM0: Main Radio Control State Machine
    writeReg(0x15, 0x1D); // FOCCFG: Frequency Offset Compensation Configuration
    writeReg(0x16, 0x1C); // BSCFG: Bit Synchronization Configuration
    writeReg(0x17, 0xC7); // AGCCTRL2: AGC Control
    writeReg(0x18, 0x00); // AGCCTRL1: AGC Control
    writeReg(0x19, 0xB2); // AGCCTRL0: AGC Control
    writeReg(0x1A, 0x00); // WOREVT1: Wor Event 1
    writeReg(0x1B, 0x00); // WOREVT0: Wor Event 0
    writeReg(0x1C, 0x00); // WORCTRL: Wor Control
    writeReg(0x1D, 0xB6); // FREND1: Front End RX Configuration
    writeReg(0x1E, 0x10); // FREND0: Front End TX Configuration
    writeReg(0x1F, 0xEA); // FSCAL3: Frequency Synthesizer Calibration
    writeReg(0x20, 0x0A); // FSCAL2: Frequency Synthesizer Calibration
    writeReg(0x21, 0x00); // FSCAL1: Frequency Synthesizer Calibration
    writeReg(0x22, 0x11); // FSCAL0: Frequency Synthesizer Calibration
    writeReg(0x23, 0x41); // RCCTRL1: RC Oscillator Configuration
    writeReg(0x24, 0x00); // RCCTRL0: RC Oscillator Configuration
    writeReg(0x25, 0x59); // FSTEST: FS Test
    writeReg(0x26, 0x7F); // PTEST: Production Test
    writeReg(0x27, 0x3F); // AGCTEST: AGC Test
    writeReg(0x28, 0x81); // TEST2: Various Test Settings
    writeReg(0x29, 0x35); // TEST1: Various Test Settings
    writeReg(0x2A, 0x09); // TEST0: Various Test Settings

    // --- PATABLE (Power Amplifier Table) ---
    // Set output power to 0dBm (0xC0)
    SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
    digitalWrite(_csPin, LOW);
    SPI.transfer(0x3E); // PATABLE address
    SPI.transfer(0xC0); // 0dBm
    digitalWrite(_csPin, HIGH);
    SPI.endTransaction();
}

void PhilipsLampLib::writeReg(uint8_t reg, uint8_t val) {
    SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
    digitalWrite(_csPin, LOW);
    SPI.transfer(reg);
    SPI.transfer(val);
    digitalWrite(_csPin, HIGH);
    SPI.endTransaction();
}

uint8_t PhilipsLampLib::readReg(uint8_t reg) {
    SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
    digitalWrite(_csPin, LOW);
    SPI.transfer(reg | 0x80);
    uint8_t val = SPI.transfer(0);
    digitalWrite(_csPin, HIGH);
    SPI.endTransaction();
    return val;
}

void PhilipsLampLib::strobe(uint8_t cmd) {
    SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
    digitalWrite(_csPin, LOW);
    SPI.transfer(cmd);
    digitalWrite(_csPin, HIGH);
    SPI.endTransaction();
}

void PhilipsLampLib::reset() {
    lampCount = 0;
}

int PhilipsLampLib::countLamps() const {
    return lampCount;
}

void PhilipsLampLib::addLamp(const uint8_t addr[8]) {
    if (lampCount >= MAX_LAMPS) return;
    memcpy(lamps[lampCount], addr, 8);
    lampCount++;
}

bool PhilipsLampLib::lampExists(const uint8_t addr[8]) const {
    for (int i = 0; i < lampCount; i++) {
        if (memcmp(lamps[i], addr, 8) == 0) return true;
    }
    return false;
}

bool PhilipsLampLib::listenRaw(uint8_t* outPacket) {
    // Check MARCSTATE to see if we are actually in RX mode
    uint8_t state = readReg(0x35) & 0x1F; 
    if (state != 0x0D) { // 0x0D is RX mode
        strobe(0x34); // Force SRX if we dropped out (due to CRC error or overflow)
    }

    uint8_t bytesInFifo = readReg(0x3B) & 0x7F;
    
    if (bytesInFifo > 0) {
        uint8_t len = readReg(0x3F); // Read length from FIFO
        if (len > 0 && len < 32) {
            SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
            digitalWrite(_csPin, LOW);
            SPI.transfer(0xFF); // Burst read from FIFO
            for (int i = 0; i < len; i++) outPacket[i+1] = SPI.transfer(0);
            outPacket[0] = len;
            digitalWrite(_csPin, HIGH);
            SPI.endTransaction();
            return true;
        }
        strobe(0x3A); // SFRX: Flush RX FIFO if invalid
        strobe(0x34); // Back to RX
    }
    return false;
}

void PhilipsLampLib::listening(uint8_t ms, void (*cb)(uint8_t* data)) {
    uint32_t start = millis();
    uint8_t packet[64];
    while (millis() - start < ms) {
        if (listenRaw(packet)) {
            // Check for LivingColors fixed byte at index 9
            if (packet[0] >= 14 && packet[9] == 0x11) {
                cb(packet);
            }
        }
        yield();
    }
}

void PhilipsLampLib::setDebugStream(Stream* s) {
    _debugStream = s;
    if (_debugStream) {
        _debugStream->println("PhilipsLampLib: Debug stream set.");
    }
}

void PhilipsLampLib::setLamps(uint8_t cmd, uint8_t h, uint8_t s, uint8_t v) {
    uint8_t packet[15];
    
    if (_debugStream) {
        _debugStream->printf("PhilipsLampLib: Setting lamps - CMD:%d, H:%d, S:%d, V:%d\n", cmd, h, s, v);
    }

    for (int i = 0; i < lampCount; i++) {
        memset(packet, 0, sizeof(packet));
        
        packet[0]  = 0x0E;            // Length (14 bytes following)
        memcpy(&packet[1], lamps[i], 8); // Lamp Address (8 bytes)
        packet[9]  = 0x11;            // Fixed Protocol Byte
        packet[10] = cmd;             // Command (ON/OFF/HSV)
        packet[11] = _serialNum++;    // Incrementing Serial Number
        packet[12] = h;               // Hue
        packet[13] = s;               // Saturation
        packet[14] = v;               // Value (Brightness)

        sendRawPacket(packet, 15);
        delay(15); // Small delay between transmissions as seen in ESPhome
    }
}

void PhilipsLampLib::setChannel(uint8_t ch) {
    writeReg(0x0A, ch); // CHANNR
}

void PhilipsLampLib::sendRawPacket(uint8_t* data, uint8_t len) {
    static const uint8_t LC_CHANNELS[] = {0x02, 0x12, 0x2A}; // Channels 2, 18, 42

    // Transmit the packet multiple times, cycling through channels for each repeat
    for (int repeat = 0; repeat < LC_TRANSMIT_REPEATS; repeat++) { 
        setChannel(LC_CHANNELS[repeat % 3]); // Cycle through channels 0, 1, 2

        strobe(0x36); // SIDLE: Go to idle state
        strobe(0x3B); // SFTX: Flush TX FIFO
        
        SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
        digitalWrite(_csPin, LOW);
        SPI.transfer(0x7F); // Burst write to TX FIFO (0x3F | 0x40)
        for (int i = 0; i < len; i++) SPI.transfer(data[i]);
        digitalWrite(_csPin, HIGH);
        SPI.endTransaction();

        strobe(0x35); // STX: Start transmitting
        delay(10); // Small delay between transmissions
    }

    // Crucial: Return to RX mode after the transmission burst is complete
    strobe(0x34); // SRX: Go back to RX mode

    if (_debugStream) {
        _debugStream->print("TX Packet: ");
        for(int i=0; i<len; i++) _debugStream->printf("%02X ", data[i]);
        _debugStream->println();
    }
}