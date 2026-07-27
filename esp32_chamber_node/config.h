/*
 * AgriQion Smart Cold Storage System - ESP32-S3 Chamber Node Configuration
 * Production Ready Hardware Pinouts & EEPROM Storage Memory Map
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================
// System Identification & Default Settings
// ==========================================
#define FIRMWARE_VERSION          102   // v1.02
#define HARDWARE_REVISION         200   // Rev 2.0
#define BUILD_NUMBER              8842  // Build 8842
#define DEFAULT_MODBUS_ADDRESS    1     // Default Modbus Slave Address (1-247)
#define DEFAULT_BAUD_RATE         9600  // Modbus RTU Baud Rate
#define MODBUS_SERIAL_PORT        Serial1

// Watchdog & Safety Timeouts
#define RS485_WATCHDOG_TIMEOUT_MS 60000  // 60s without gateway -> Switch to Autonomous Mode
#define COMPRESSOR_MIN_OFF_TIME_MS 300000 // 5 Minutes anti-short-cycle delay

// ==========================================
// EEPROM Memory Allocation Map (512 Bytes)
// ==========================================
#define EEPROM_SIZE               512
#define EEPROM_ADDR_MAGIC         0     // Magic byte (0xA5)
#define EEPROM_ADDR_NODE_ID       1     // Node Modbus Slave Address (1 byte)
#define EEPROM_ADDR_CALIB_TEMP    2     // Float (4 bytes) offset temp
#define EEPROM_ADDR_CALIB_HUM     6     // Float (4 bytes) offset hum
#define EEPROM_ADDR_CALIB_CO2     10    // Float (4 bytes) offset co2
#define EEPROM_ADDR_CALIB_ETH     14    // Float (4 bytes) offset ethylene
#define EEPROM_ADDR_SAFE_TEMP_MIN 18    // Float (4 bytes) fallback min temp
#define EEPROM_ADDR_SAFE_TEMP_MAX 22    // Float (4 bytes) fallback max temp
#define EEPROM_ADDR_COMP_HOURS    26    // Float (4 bytes) compressor total hours
#define EEPROM_ADDR_FAN_HOURS     30    // Float (4 bytes) fan total hours
#define EEPROM_ADDR_RELAY_CYCLES  34    // uint32_t (4 bytes) total relay switch cycles
#define EEPROM_ADDR_SERIAL_NUM    38    // uint32_t (4 bytes) serial number

// ==========================================
// GPIO Pin Mapping for ESP32-S3
// ==========================================

// RS485 Modbus Transceiver (MAX485 / SP3485)
#define RS485_RX_PIN              18
#define RS485_TX_PIN              17
#define RS485_DE_RE_PIN           19    // High = Transmit, Low = Receive

// I2C Bus (SHT85, ADS1115 ADC, Sensirion SDP810 Airflow)
#define I2C_SDA_PIN               8
#define I2C_SCL_PIN               9

// SPI Bus (MAX31865 RTD PT1000 & ADE9153A Power Monitor)
#define SPI_SCK_PIN               12
#define SPI_MISO_PIN              13
#define SPI_MOSI_PIN              11
#define MAX31865_CS_PIN           10    // PT1000 Class A CS Pin
#define ADE9153A_CS_PIN           14    // Power Meter CS Pin

// Vaisala GMP252 CO2 Sensor (UART2)
#define VAI_CO2_RX_PIN            15
#define VAI_CO2_TX_PIN            16

// Digital & Interrupt Inputs
#define DOOR_REED_SWITCH_PIN      3     // Door status (Low = Closed, High = Open)
#define REFRIGERANT_LEAK_PIN      4     // Leak detector digital output (Active Low)

// Actuator Relay Output Pins (Active HIGH Relay Board)
#define RELAY_COMPRESSOR          35
#define RELAY_EVAP_FAN            36
#define RELAY_CONDENSER_FAN       37
#define RELAY_DAMPER              38
#define RELAY_HUMIDIFIER          39
#define RELAY_DEHUMIDIFIER        40
#define RELAY_HEATER              41
#define RELAY_ALARM_SIREN         42
#define RELAY_LIGHTING            45

// Status Indicators
#define LED_HEARTBEAT_PIN         21    // Status / Heartbeat LED
#define LED_FAULT_PIN             47    // Fault Indicator LED

#endif // CONFIG_H
