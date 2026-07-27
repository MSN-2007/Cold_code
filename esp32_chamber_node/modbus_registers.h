/*
 * AgriQion Smart Cold Storage System - ESP32-S3 Chamber Node
 * Modbus RTU Register Map Specification (Function 03/04/06/16)
 * Industrial Production Revision v1.02
 */

#ifndef MODBUS_REGISTERS_H
#define MODBUS_REGISTERS_H

#include <stdint.h>

// Total register allocations
#define INPUT_REG_COUNT    32
#define HOLDING_REG_COUNT  48

// ==========================================================
// INPUT REGISTERS (Read-Only 16-bit Words, Func 0x04)
// ==========================================================

// Environmental Sensor Telemetry
#define REG_IN_TEMP_C_X100        0x0000 // Temp * 100 (°C) (e.g. 350 = 3.50°C)
#define REG_IN_HUMIDITY_X100      0x0001 // Relative Humidity * 100 (%) (e.g. 8550 = 85.50%)
#define REG_IN_CO2_PPM            0x0002 // CO2 Concentration (ppm)
#define REG_IN_ETHYLENE_PPM_X100  0x0003 // Ethylene Concentration * 100 (ppm)
#define REG_IN_O2_PCT_X100        0x0004 // Oxygen Percentage * 100 (%)
#define REG_IN_NH3_PPM_X100       0x0005 // Ammonia * 100 (ppm)
#define REG_IN_PRESSURE_PA_X10    0x0006 // Differential Pressure * 10 (Pa)
#define REG_IN_AIRFLOW_MS_X100    0x0007 // Airflow Velocity * 100 (m/s)

// Electrical Telemetry
#define REG_IN_VOLTAGE_V_X10      0x0008 // AC Line Voltage * 10 (V)
#define REG_IN_CURRENT_A_X100     0x0009 // Load Current * 100 (A)
#define REG_IN_POWER_W            0x000A // Active Power Load (W)

// Discrete Status & Diagnostics Flags
#define REG_IN_DOOR_STATUS        0x000B // 0 = Closed, 1 = Open
#define REG_IN_LEAK_STATUS        0x000C // 0 = Normal, 1 = Refrigerant Leak Detected
#define REG_IN_FAULT_FLAGS        0x000D // Fault Bitmask (Bit0=RS485 Fail, Bit1=PT1000 Fail, Bit2=SHT85 Fail, Bit3=ADC Fail, Bit4=CO2 Fail, Bit5=Leak, Bit6=OverTemp)
#define REG_IN_COMP_STATE         0x000E // Actual Compressor Status (0=OFF, 1=ON, 2=Short-Cycle Delay)
#define REG_IN_UPTIME_SEC         0x000F // Node Uptime (Seconds)

// System Identification & Versioning
#define REG_IN_FIRMWARE_VER       0x0010 // Firmware Version (102 = v1.02)
#define REG_IN_HARDWARE_REV       0x0011 // Hardware Revision (200 = Rev 2.0)
#define REG_IN_BUILD_NUMBER       0x0012 // Build Number (e.g. 8842)
#define REG_IN_DIAG_STATUS        0x0013 // Boot Diagnostic Code (0 = PASS, Bitmask of Failures)
#define REG_IN_SERIAL_NUM_1       0x0014 // Device Serial Number Part 1
#define REG_IN_SERIAL_NUM_2       0x0015 // Device Serial Number Part 2

// Maintenance & Diagnostic Counters
#define REG_IN_COMP_RUN_HOURS     0x0016 // Compressor Total Runtime (Hours)
#define REG_IN_FAN_RUN_HOURS      0x0017 // Evaporator Fan Total Runtime (Hours)
#define REG_IN_RELAY_CYCLES       0x0018 // Total Relay Switching Cycles
#define REG_IN_PACKET_COUNT       0x0019 // Valid Modbus RTU Packets Received
#define REG_IN_CRC_ERRORS         0x001A // Modbus CRC Frame Error Counter

// ==========================================================
// HOLDING REGISTERS (Read/Write 16-bit Words, Func 0x03, 0x06, 0x10)
// ==========================================================

// Manual Actuator Commands (Override Control)
#define REG_HOLD_COMP_CMD         0x0000 // 0=Auto, 1=Force OFF, 2=Force ON
#define REG_HOLD_EVAP_FAN_CMD     0x0001 // 0=Auto, 1=Force OFF, 2=Force ON
#define REG_HOLD_COND_FAN_CMD     0x0002 // 0=Auto, 1=Force OFF, 2=Force ON
#define REG_HOLD_DAMPER_POS_PCT   0x0003 // Damper opening percentage (0 - 100%)
#define REG_HOLD_HUMIDIFIER_CMD   0x0004 // 0=OFF, 1=ON
#define REG_HOLD_HEATER_CMD       0x0005 // 0=OFF, 1=ON
#define REG_HOLD_ALARM_CMD        0x0006 // 0=OFF, 1=ON
#define REG_HOLD_LIGHTING_CMD     0x0007 // 0=OFF, 1=ON

// Operational Setpoints & Control Boundaries
#define REG_HOLD_TARGET_TEMP_X10  0x0010 // Target Chamber Temperature * 10 (°C) (e.g. 40 = 4.0°C)
#define REG_HOLD_TARGET_HUM_X10   0x0011 // Target Relative Humidity * 10 (%) (e.g. 900 = 90.0%)
#define REG_HOLD_MAX_CO2_PPM      0x0012 // Max Allowable CO2 threshold (ppm)
#define REG_HOLD_HYSTERESIS_X10   0x0013 // Temperature Control Hysteresis Band * 10 (°C) (e.g. 15 = 1.5°C)

// Sensor Calibration Offsets
#define REG_HOLD_CALIB_TEMP_X100  0x0018 // Signed Temperature Offset * 100 (°C) (e.g. -50 = -0.50°C)
#define REG_HOLD_CALIB_HUM_X100   0x0019 // Signed Humidity Offset * 100 (%)
#define REG_HOLD_CALIB_CO2_PPM    0x001A // Signed CO2 Calibration Offset (ppm)

// System Clock & Provisioning
#define REG_HOLD_RTC_EPOCH_HIGH   0x001C // System Time Sync Epoch (High 16-bits)
#define REG_HOLD_RTC_EPOCH_LOW    0x001D // System Time Sync Epoch (Low 16-bits)
#define REG_HOLD_MODBUS_ADDRESS   0x001F // Slave Address (1 - 247)
#define REG_HOLD_SYSTEM_CMD       0x0020 // Command Register (1=Self-Test, 2=Reboot, 3=Reset Maintenance, 4=Factory Reset EEPROM)

// Modbus Exception Codes
#define MODBUS_EX_ILLEGAL_FUNCTION 0x01
#define MODBUS_EX_ILLEGAL_ADDRESS  0x02
#define MODBUS_EX_ILLEGAL_VALUE    0x03
#define MODBUS_EX_SLAVE_FAILURE    0x04

typedef struct {
  uint16_t input_registers[INPUT_REG_COUNT];
  uint16_t holding_registers[HOLDING_REG_COUNT];
} ModbusRegisterSpace;

#endif // MODBUS_REGISTERS_H
