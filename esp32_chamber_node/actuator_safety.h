/*
 * AgriQion Smart Cold Storage System - ESP32-S3 Chamber Node
 * Actuator Driver & Safety Execution Loop Header
 */

#ifndef ACTUATOR_SAFETY_H
#define ACTUATOR_SAFETY_H

#include <Arduino.h>
#include "config.h"
#include "modbus_registers.h"
#include "sensor_manager.h"

enum ActuatorState {
    STATE_OFF = 0,
    STATE_ON = 1,
    STATE_SHORT_CYCLE_DELAY = 2
};

class ActuatorSafetyManager {
public:
    ActuatorSafetyManager();
    void begin();
    void update(ModbusRegisterSpace &regSpace, SensorManager &sensorMgr, unsigned long lastModbusRxTime);

    bool isCompressorRunning();
    ActuatorState getCompressorState();

    // Maintenance Metrics
    float getCompressorRunHours();
    float getEvapFanRunHours();
    uint32_t getRelayCycleCount();

private:
    ActuatorState _compressorState;
    unsigned long _lastCompressorOffTime;
    unsigned long _lastCompressorOnTime;

    float _compRunHours;
    float _fanRunHours;
    uint32_t _relayCycleCount;
    unsigned long _lastHourCheckTime;

    bool _evapFanState;
    bool _condenserFanState;
    bool _damperState;
    bool _humidifierState;
    bool _heaterState;
    bool _alarmState;

    void processCommands(ModbusRegisterSpace &regSpace, SensorManager &sensorMgr);
    void executeAutonomousSafetyLoop(ModbusRegisterSpace &regSpace, SensorManager &sensorMgr);
    void updateLEDIndicators(ModbusRegisterSpace &regSpace, bool commsAlive);
    void setRelay(uint8_t pin, bool state);
};

#endif // ACTUATOR_SAFETY_H
