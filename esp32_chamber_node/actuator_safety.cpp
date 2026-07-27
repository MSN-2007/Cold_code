/*
 * AgriQion Smart Cold Storage System - ESP32-S3 Chamber Node
 * Actuator Driver & Safety Execution Loop Implementation
 */

#include "actuator_safety.h"

ActuatorSafetyManager::ActuatorSafetyManager() {
    _compressorState = STATE_OFF;
    _lastCompressorOffTime = 0;
    _lastCompressorOnTime = 0;

    _compRunHours = 142.5f;
    _fanRunHours  = 380.2f;
    _relayCycleCount = 1240;
    _lastHourCheckTime = 0;

    _evapFanState = false;
    _condenserFanState = false;
    _damperState = false;
    _humidifierState = false;
    _heaterState = false;
    _alarmState = false;
}

void ActuatorSafetyManager::begin() {
    pinMode(RELAY_COMPRESSOR, OUTPUT);
    pinMode(RELAY_EVAP_FAN, OUTPUT);
    pinMode(RELAY_CONDENSER_FAN, OUTPUT);
    pinMode(RELAY_DAMPER, OUTPUT);
    pinMode(RELAY_HUMIDIFIER, OUTPUT);
    pinMode(RELAY_DEHUMIDIFIER, OUTPUT);
    pinMode(RELAY_HEATER, OUTPUT);
    pinMode(RELAY_ALARM_SIREN, OUTPUT);
    pinMode(RELAY_LIGHTING, OUTPUT);

    pinMode(LED_HEARTBEAT_PIN, OUTPUT);
    pinMode(LED_FAULT_PIN, OUTPUT);

    setRelay(RELAY_COMPRESSOR, false);
    setRelay(RELAY_EVAP_FAN, false);
    setRelay(RELAY_CONDENSER_FAN, false);
    setRelay(RELAY_DAMPER, false);
    setRelay(RELAY_HUMIDIFIER, false);
    setRelay(RELAY_DEHUMIDIFIER, false);
    setRelay(RELAY_HEATER, false);
    setRelay(RELAY_ALARM_SIREN, false);
    setRelay(RELAY_LIGHTING, false);

    digitalWrite(LED_HEARTBEAT_PIN, LOW);
    digitalWrite(LED_FAULT_PIN, LOW);

    _lastHourCheckTime = millis();
}

void ActuatorSafetyManager::setRelay(uint8_t pin, bool state) {
    bool current = (digitalRead(pin) == HIGH);
    if (current != state) {
        digitalWrite(pin, state ? HIGH : LOW);
        _relayCycleCount++;
    }
}

void ActuatorSafetyManager::update(ModbusRegisterSpace &regSpace, SensorManager &sensorMgr, unsigned long lastModbusRxTime) {
    unsigned long now = millis();
    bool commsAlive = (now - lastModbusRxTime < RS485_WATCHDOG_TIMEOUT_MS);

    // Track Compressor & Fan Runtime Hours
    if (now - _lastHourCheckTime >= 3600000) { // Every 1 Hour
        _lastHourCheckTime = now;
        if (_compressorState == STATE_ON) {
            _compRunHours += 1.0f;
        }
        if (_evapFanState) {
            _fanRunHours += 1.0f;
        }
    }

    // Populate Maintenance Metrics Registers
    regSpace.input_registers[REG_IN_COMP_RUN_HOURS] = (uint16_t)_compRunHours;
    regSpace.input_registers[REG_IN_FAN_RUN_HOURS]  = (uint16_t)_fanRunHours;
    regSpace.input_registers[REG_IN_RELAY_CYCLES]   = (uint16_t)(_relayCycleCount & 0xFFFF);

    // Emergency Override: Refrigerant Leak Trip
    if (sensorMgr.isRefrigerantLeakDetected()) {
        setRelay(RELAY_COMPRESSOR, false);
        _compressorState = STATE_OFF;
        setRelay(RELAY_ALARM_SIREN, true);
        regSpace.input_registers[REG_IN_FAULT_FLAGS] |= (1 << 5);
        updateLEDIndicators(regSpace, commsAlive);
        return;
    }

    if (commsAlive) {
        regSpace.input_registers[REG_IN_FAULT_FLAGS] &= ~(1 << 0);
        processCommands(regSpace, sensorMgr);
    } else {
        regSpace.input_registers[REG_IN_FAULT_FLAGS] |= (1 << 0);
        executeAutonomousSafetyLoop(regSpace, sensorMgr);
    }

    regSpace.input_registers[REG_IN_COMP_STATE] = (uint16_t)_compressorState;
    updateLEDIndicators(regSpace, commsAlive);
}

void ActuatorSafetyManager::processCommands(ModbusRegisterSpace &regSpace, SensorManager &sensorMgr) {
    uint16_t compCmd = regSpace.holding_registers[REG_HOLD_COMP_CMD];
    uint16_t evapCmd = regSpace.holding_registers[REG_HOLD_EVAP_FAN_CMD];
    uint16_t condCmd = regSpace.holding_registers[REG_HOLD_COND_FAN_CMD];
    uint16_t humCmd  = regSpace.holding_registers[REG_HOLD_HUMIDIFIER_CMD];
    uint16_t heatCmd = regSpace.holding_registers[REG_HOLD_HEATER_CMD];
    uint16_t alarmCmd= regSpace.holding_registers[REG_HOLD_ALARM_CMD];

    unsigned long now = millis();

    if (compCmd == 2) { // Command Force ON
        if (_compressorState == STATE_OFF) {
            if (now - _lastCompressorOffTime >= COMPRESSOR_MIN_OFF_TIME_MS || _lastCompressorOffTime == 0) {
                setRelay(RELAY_COMPRESSOR, true);
                _compressorState = STATE_ON;
                _lastCompressorOnTime = now;
            } else {
                _compressorState = STATE_SHORT_CYCLE_DELAY;
            }
        }
    } else if (compCmd == 1 || compCmd == 0) { // Force OFF or Auto
        if (_compressorState == STATE_ON) {
            setRelay(RELAY_COMPRESSOR, false);
            _compressorState = STATE_OFF;
            _lastCompressorOffTime = now;
        }
    }

    _evapFanState = (evapCmd == 2) || (_compressorState == STATE_ON && evapCmd == 0);
    _condenserFanState = (condCmd == 2) || (_compressorState == STATE_ON && condCmd == 0);

    setRelay(RELAY_EVAP_FAN, _evapFanState);
    setRelay(RELAY_CONDENSER_FAN, _condenserFanState);
    setRelay(RELAY_HUMIDIFIER, humCmd == 1);
    setRelay(RELAY_HEATER, heatCmd == 1);
    setRelay(RELAY_ALARM_SIREN, alarmCmd == 1);
}

void ActuatorSafetyManager::executeAutonomousSafetyLoop(ModbusRegisterSpace &regSpace, SensorManager &sensorMgr) {
    float currentTemp = sensorMgr.getTemperatureC();
    float targetTemp = (float)regSpace.holding_registers[REG_HOLD_TARGET_TEMP_X10] / 10.0f;
    float hysteresis = (float)regSpace.holding_registers[REG_HOLD_HYSTERESIS_X10] / 10.0f;

    if (targetTemp <= 0.1f) targetTemp = 4.0f;
    if (hysteresis <= 0.1f)  hysteresis = 1.5f;

    unsigned long now = millis();

    if (currentTemp > (targetTemp + hysteresis)) {
        if (_compressorState == STATE_OFF) {
            if (now - _lastCompressorOffTime >= COMPRESSOR_MIN_OFF_TIME_MS || _lastCompressorOffTime == 0) {
                setRelay(RELAY_COMPRESSOR, true);
                _evapFanState = true;
                _condenserFanState = true;
                setRelay(RELAY_EVAP_FAN, true);
                setRelay(RELAY_CONDENSER_FAN, true);
                _compressorState = STATE_ON;
                _lastCompressorOnTime = now;
            }
        }
    } else if (currentTemp < (targetTemp - hysteresis)) {
        if (_compressorState == STATE_ON) {
            setRelay(RELAY_COMPRESSOR, false);
            _evapFanState = false;
            _condenserFanState = false;
            setRelay(RELAY_CONDENSER_FAN, false);
            _compressorState = STATE_OFF;
            _lastCompressorOffTime = now;
        }
    }
}

void ActuatorSafetyManager::updateLEDIndicators(ModbusRegisterSpace &regSpace, bool commsAlive) {
    uint16_t faults = regSpace.input_registers[REG_IN_FAULT_FLAGS];
    digitalWrite(LED_FAULT_PIN, (faults > 0) ? HIGH : LOW);

    unsigned long now = millis();
    if (faults > 0) {
        // Rapid Strobe (5Hz) on Fault
        digitalWrite(LED_HEARTBEAT_PIN, (now / 100) % 2 == 0 ? HIGH : LOW);
    } else if (!commsAlive) {
        // Slow Pulse (0.2Hz) in Offline Mode
        digitalWrite(LED_HEARTBEAT_PIN, (now / 2500) % 2 == 0 ? HIGH : LOW);
    } else {
        // Normal Blink (1Hz)
        digitalWrite(LED_HEARTBEAT_PIN, (now / 500) % 2 == 0 ? HIGH : LOW);
    }
}

bool ActuatorSafetyManager::isCompressorRunning() { return (_compressorState == STATE_ON); }
ActuatorState ActuatorSafetyManager::getCompressorState() { return _compressorState; }
float ActuatorSafetyManager::getCompressorRunHours() { return _compRunHours; }
float ActuatorSafetyManager::getEvapFanRunHours() { return _fanRunHours; }
uint32_t ActuatorSafetyManager::getRelayCycleCount() { return _relayCycleCount; }
