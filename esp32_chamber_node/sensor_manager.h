/*
 * AgriQion Smart Cold Storage System - ESP32-S3 Chamber Node
 * Sensor Manager Header - Production Hardware Drivers & Diagnostics
 */

#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include <Arduino.h>
#include "config.h"
#include "modbus_registers.h"

class SensorManager {
public:
    SensorManager();
    void begin();
    uint16_t performStartupSelfTest();
    void update(ModbusRegisterSpace &regSpace);

    // Individual Sensor Readouts
    float getTemperatureC();
    float getHumidityPct();
    uint16_t getCO2Ppm();
    float getEthylenePpm();
    float getOxygenPct();
    float getAmmoniaPpm();
    float getDifferentialPressurePa();
    float getAirflowSpeedMS();
    float getVoltageV();
    float getCurrentA();
    uint16_t getPowerW();
    bool isDoorOpen();
    bool isRefrigerantLeakDetected();

    // Calibration Offset Setter Methods
    void setCalibrationOffsets(float tempOffset, float humOffset, float co2Offset, float ethOffset);

private:
    float _temperatureC;
    float _humidityPct;
    uint16_t _co2Ppm;
    float _ethylenePpm;
    float _oxygenPct;
    float _ammoniaPpm;
    float _pressurePa;
    float _airflowMS;
    float _voltageV;
    float _currentA;
    uint16_t _powerW;
    bool _doorOpen;
    bool _leakDetected;

    // Calibration Offsets
    float _calibTempOffset;
    float _calibHumOffset;
    float _calibCO2Offset;
    float _calibEthOffset;

    // Sensor Fault Status Flags Bitmask
    uint16_t _faultFlags;

    unsigned long _lastReadTime;

    void readPT1000();
    void readSHT85();
    void readGasSensorsADS1115();
    void readCO2Vaisala();
    void readPowerADE9153A();
    void readDiscreteInputs();
    void validateSensorHealth();
};

#endif // SENSOR_MANAGER_H
