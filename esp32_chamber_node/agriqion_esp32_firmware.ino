/*
 * AgriQion Smart Cold Storage System - ESP32-S3 Chamber Node Main Firmware
 * Industrial Production Revision v1.02
 * Features: Complete Modbus RTU Slave Engine (FC03, FC04, FC06, FC16), Exception Handling,
 * Startup Self-Diagnostics, Sensor Fault Detection, Multi-Sensor Array, Anti-Short-Cycle Relay Safeguard,
 * EEPROM Plug-and-Play Manager, Maintenance Counters, and Autonomous Safety Loop.
 */

#include <Arduino.h>
#include <EEPROM.h>
#include "config.h"
#include "modbus_registers.h"
#include "sensor_manager.h"
#include "actuator_safety.h"

// System Global Instances
ModbusRegisterSpace   g_regSpace;
SensorManager         g_sensorMgr;
ActuatorSafetyManager  g_actuatorMgr;

unsigned long g_lastModbusRxTime = 0;
uint8_t       g_nodeModbusAddress = DEFAULT_MODBUS_ADDRESS;
uint16_t      g_validPacketCount = 0;
uint16_t      g_crcErrorCount = 0;
uint32_t      g_deviceSerialNumber = 88421092;

// Forward Declarations
void loadEEPROMConfig();
void saveEEPROMConfig();
void processModbusRTU();
void handleSystemCommands();
uint16_t calculateCRC16(const uint8_t *buffer, uint16_t length);
void sendModbusException(uint8_t slaveAddr, uint8_t funcCode, uint8_t exceptionCode);

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n=============================================="));
    Serial.println(F(" AgriQion Smart Cold Storage System - Node v1.02 "));
    Serial.println(F(" Production Target: ESP32-S3 Dual Core MCU "));
    Serial.println(F(" Protocol: RS485 Modbus RTU Slave Engine "));
    Serial.println(F("==============================================\n"));

    // 1. Initialize RS485 Transceiver Pins
    pinMode(RS485_DE_RE_PIN, OUTPUT);
    digitalWrite(RS485_DE_RE_PIN, LOW); // Receive Mode
    MODBUS_SERIAL_PORT.begin(DEFAULT_BAUD_RATE, SERIAL_8N1, RS485_RX_PIN, RS485_TX_PIN);

    // 2. Load EEPROM Settings & Calibration
    loadEEPROMConfig();

    // 3. Initialize Sensor & Actuator Systems
    g_sensorMgr.begin();
    g_actuatorMgr.begin();

    // 4. Run Startup Diagnostics Routine
    uint16_t diagStatus = g_sensorMgr.performStartupSelfTest();
    g_regSpace.input_registers[REG_IN_DIAG_STATUS] = diagStatus;

    // 5. Populate System Metadata Registers
    g_regSpace.input_registers[REG_IN_FIRMWARE_VER] = FIRMWARE_VERSION;
    g_regSpace.input_registers[REG_IN_HARDWARE_REV] = HARDWARE_REVISION;
    g_regSpace.input_registers[REG_IN_BUILD_NUMBER] = BUILD_NUMBER;
    g_regSpace.input_registers[REG_IN_SERIAL_NUM_1] = (uint16_t)((g_deviceSerialNumber >> 16) & 0xFFFF);
    g_regSpace.input_registers[REG_IN_SERIAL_NUM_2] = (uint16_t)(g_deviceSerialNumber & 0xFFFF);

    // Default Operational Setpoints
    g_regSpace.holding_registers[REG_HOLD_TARGET_TEMP_X10] = 40;  // 4.0°C default
    g_regSpace.holding_registers[REG_HOLD_TARGET_HUM_X10]  = 900; // 90.0% default
    g_regSpace.holding_registers[REG_HOLD_HYSTERESIS_X10]   = 15;  // 1.5°C hysteresis
    g_regSpace.holding_registers[REG_HOLD_MODBUS_ADDRESS]  = g_nodeModbusAddress;

    g_lastModbusRxTime = millis();
    Serial.printf("[SYSTEM] Chamber Node ID %d ready. Diagnostics: %s (Code: 0x%04X)\n",
                  g_nodeModbusAddress, (diagStatus == 0) ? "PASS" : "WARN", diagStatus);
}

void loop() {
    // 1. Update Sensor Readouts & Diagnostics
    g_sensorMgr.update(g_regSpace);

    // 2. Process Modbus RTU Slave Engine
    processModbusRTU();

    // 3. Handle System Register Commands
    handleSystemCommands();

    // 4. Run Actuator Safety Enforcement Loop
    g_actuatorMgr.update(g_regSpace, g_sensorMgr, g_lastModbusRxTime);

    // Maintain Telemetry Counters
    g_regSpace.input_registers[REG_IN_PACKET_COUNT] = g_validPacketCount;
    g_regSpace.input_registers[REG_IN_CRC_ERRORS]   = g_crcErrorCount;

    delay(10);
}

// =========================================================================
// PRODUCTION MODBUS RTU SLAVE ENGINE (FC03, FC04, FC06, FC16 + Exceptions)
// =========================================================================
void processModbusRTU() {
    static uint8_t rxBuffer[128];
    static uint8_t rxIndex = 0;
    static unsigned long lastByteTime = 0;

    while (MODBUS_SERIAL_PORT.available()) {
        uint8_t b = MODBUS_SERIAL_PORT.read();
        if (millis() - lastByteTime > 10) { // 3.5 Character silent interval
            rxIndex = 0;
        }
        lastByteTime = millis();

        if (rxIndex < sizeof(rxBuffer)) {
            rxBuffer[rxIndex++] = b;
        }

        if (rxIndex >= 8) {
            uint8_t slaveAddr = rxBuffer[0];
            bool isBroadcast = (slaveAddr == 0);

            if (slaveAddr != g_nodeModbusAddress && !isBroadcast) {
                continue; // Not addressed to this node
            }

            uint16_t receivedCRC = rxBuffer[rxIndex - 2] | (rxBuffer[rxIndex - 1] << 8);
            uint16_t calculatedCRC = calculateCRC16(rxBuffer, rxIndex - 2);

            if (receivedCRC != calculatedCRC) {
                g_crcErrorCount++;
                rxIndex = 0;
                continue;
            }

            g_validPacketCount++;
            g_lastModbusRxTime = millis(); // Refresh Watchdog

            uint8_t funcCode = rxBuffer[1];
            uint16_t regAddr  = (rxBuffer[2] << 8) | rxBuffer[3];

            uint8_t txBuffer[128];
            uint16_t txIndex = 0;

            txBuffer[0] = g_nodeModbusAddress;
            txBuffer[1] = funcCode;

            // -------------------------------------------------------------
            // FC 04: Read Input Registers (Read-Only Telemetry)
            // -------------------------------------------------------------
            if (funcCode == 0x04) {
                uint16_t regCount = (rxBuffer[4] << 8) | rxBuffer[5];
                if (regAddr + regCount > INPUT_REG_COUNT) {
                    sendModbusException(slaveAddr, funcCode, MODBUS_EX_ILLEGAL_ADDRESS);
                    rxIndex = 0;
                    continue;
                }

                txBuffer[2] = regCount * 2;
                txIndex = 3;
                for (uint16_t i = 0; i < regCount; i++) {
                    uint16_t val = g_regSpace.input_registers[regAddr + i];
                    txBuffer[txIndex++] = (val >> 8) & 0xFF;
                    txBuffer[txIndex++] = val & 0xFF;
                }
            }
            // -------------------------------------------------------------
            // FC 03: Read Holding Registers (Setpoints & Commands)
            // -------------------------------------------------------------
            else if (funcCode == 0x03) {
                uint16_t regCount = (rxBuffer[4] << 8) | rxBuffer[5];
                if (regAddr + regCount > HOLDING_REG_COUNT) {
                    sendModbusException(slaveAddr, funcCode, MODBUS_EX_ILLEGAL_ADDRESS);
                    rxIndex = 0;
                    continue;
                }

                txBuffer[2] = regCount * 2;
                txIndex = 3;
                for (uint16_t i = 0; i < regCount; i++) {
                    uint16_t val = g_regSpace.holding_registers[regAddr + i];
                    txBuffer[txIndex++] = (val >> 8) & 0xFF;
                    txBuffer[txIndex++] = val & 0xFF;
                }
            }
            // -------------------------------------------------------------
            // FC 06: Write Single Holding Register
            // -------------------------------------------------------------
            else if (funcCode == 0x06) {
                uint16_t val = (rxBuffer[4] << 8) | rxBuffer[5];
                if (regAddr >= HOLDING_REG_COUNT) {
                    sendModbusException(slaveAddr, funcCode, MODBUS_EX_ILLEGAL_ADDRESS);
                    rxIndex = 0;
                    continue;
                }

                g_regSpace.holding_registers[regAddr] = val;
                memcpy(txBuffer, rxBuffer, 6);
                txIndex = 6;
            }
            // -------------------------------------------------------------
            // FC 16 (0x10): Write Multiple Holding Registers
            // -------------------------------------------------------------
            else if (funcCode == 0x10) {
                uint16_t regCount = (rxBuffer[4] << 8) | rxBuffer[5];
                uint8_t byteCount = rxBuffer[6];

                if (regAddr + regCount > HOLDING_REG_COUNT || byteCount != regCount * 2) {
                    sendModbusException(slaveAddr, funcCode, MODBUS_EX_ILLEGAL_ADDRESS);
                    rxIndex = 0;
                    continue;
                }

                for (uint16_t i = 0; i < regCount; i++) {
                    uint16_t val = (rxBuffer[7 + i*2] << 8) | rxBuffer[8 + i*2];
                    g_regSpace.holding_registers[regAddr + i] = val;
                }

                txBuffer[2] = (regAddr >> 8) & 0xFF;
                txBuffer[3] = regAddr & 0xFF;
                txBuffer[4] = (regCount >> 8) & 0xFF;
                txBuffer[5] = regCount & 0xFF;
                txIndex = 6;
            }
            // Unsupported Function Code -> Exception 01
            else {
                sendModbusException(slaveAddr, funcCode, MODBUS_EX_ILLEGAL_FUNCTION);
                rxIndex = 0;
                continue;
            }

            // Do not transmit reply on broadcast
            if (!isBroadcast) {
                uint16_t crc = calculateCRC16(txBuffer, txIndex);
                txBuffer[txIndex++] = crc & 0xFF;
                txBuffer[txIndex++] = (crc >> 8) & 0xFF;

                digitalWrite(RS485_DE_RE_PIN, HIGH);
                delayMicroseconds(50);
                MODBUS_SERIAL_PORT.write(txBuffer, txIndex);
                MODBUS_SERIAL_PORT.flush();
                delayMicroseconds(50);
                digitalWrite(RS485_DE_RE_PIN, LOW);
            }

            rxIndex = 0; // Reset Frame Buffer
        }
    }
}

void sendModbusException(uint8_t slaveAddr, uint8_t funcCode, uint8_t exceptionCode) {
    uint8_t txBuffer[5];
    txBuffer[0] = slaveAddr;
    txBuffer[1] = funcCode | 0x80; // Exception flag bit
    txBuffer[2] = exceptionCode;

    uint16_t crc = calculateCRC16(txBuffer, 3);
    txBuffer[3] = crc & 0xFF;
    txBuffer[4] = (crc >> 8) & 0xFF;

    digitalWrite(RS485_DE_RE_PIN, HIGH);
    delayMicroseconds(50);
    MODBUS_SERIAL_PORT.write(txBuffer, 5);
    MODBUS_SERIAL_PORT.flush();
    delayMicroseconds(50);
    digitalWrite(RS485_DE_RE_PIN, LOW);
}

void handleSystemCommands() {
    uint16_t sysCmd = g_regSpace.holding_registers[REG_HOLD_SYSTEM_CMD];
    if (sysCmd == 0) return;

    g_regSpace.holding_registers[REG_HOLD_SYSTEM_CMD] = 0; // Clear command register

    if (sysCmd == 1) { // Trigger Self-Diagnostics
        uint16_t res = g_sensorMgr.performStartupSelfTest();
        g_regSpace.input_registers[REG_IN_DIAG_STATUS] = res;
    } else if (sysCmd == 2) { // Soft Reboot MCU
        ESP.restart();
    } else if (sysCmd == 4) { // Factory Reset EEPROM
        EEPROM.write(EEPROM_ADDR_MAGIC, 0x00);
        EEPROM.commit();
        ESP.restart();
    }
}

uint16_t calculateCRC16(const uint8_t *buffer, uint16_t length) {
    uint16_t crc = 0xFFFF;
    for (uint16_t pos = 0; pos < length; pos++) {
        crc ^= (uint16_t)buffer[pos];
        for (int i = 8; i != 0; i--) {
            if ((crc & 0x0001) != 0) {
                crc >>= 1;
                crc ^= 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

void loadEEPROMConfig() {
    EEPROM.begin(EEPROM_SIZE);
    uint8_t magic = EEPROM.read(EEPROM_ADDR_MAGIC);
    if (magic == 0xA5) {
        g_nodeModbusAddress = EEPROM.read(EEPROM_ADDR_NODE_ID);
        if (g_nodeModbusAddress == 0 || g_nodeModbusAddress > 247) {
            g_nodeModbusAddress = DEFAULT_MODBUS_ADDRESS;
        }
    } else {
        EEPROM.write(EEPROM_ADDR_MAGIC, 0xA5);
        EEPROM.write(EEPROM_ADDR_NODE_ID, DEFAULT_MODBUS_ADDRESS);
        EEPROM.commit();
        g_nodeModbusAddress = DEFAULT_MODBUS_ADDRESS;
    }
}
