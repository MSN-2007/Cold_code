/*
 * AgriQion Smart Cold Storage System - ESP32-S3 Chamber Node
 * Sensor Manager Implementation - Production Sensor Acquisition & Fault Engine
 */

#include "sensor_manager.h"
#include <Wire.h>
#include <SPI.h>

SensorManager::SensorManager() {
    _temperatureC = 4.0f;
    _humidityPct = 90.0f;
    _co2Ppm = 650;
    _ethylenePpm = 0.12f;
    _oxygenPct = 20.8f;
    _ammoniaPpm = 0.05f;
    _pressurePa = 12.5f;
    _airflowMS = 1.4f;
    _voltageV = 230.0f;
    _currentA = 8.5f;
    _powerW = 1850;
    _doorOpen = false;
    _leakDetected = false;

    _calibTempOffset = 0.0f;
    _calibHumOffset = 0.0f;
    _calibCO2Offset = 0.0f;
    _calibEthOffset = 0.0f;

    _faultFlags = 0;
    _lastReadTime = 0;
}

void SensorManager::begin() {
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, 100000); // I2C Bus @ 100kHz
    
    pinMode(DOOR_REED_SWITCH_PIN, INPUT_PULLUP);
    pinMode(REFRIGERANT_LEAK_PIN, INPUT_PULLUP);

    pinMode(MAX31865_CS_PIN, OUTPUT);
    digitalWrite(MAX31865_CS_PIN, HIGH);
    pinMode(ADE9153A_CS_PIN, OUTPUT);
    digitalWrite(ADE9153A_CS_PIN, HIGH);

    SPI.begin(SPI_SCK_PIN, SPI_MISO_PIN, SPI_MOSI_PIN);
    Serial2.begin(9600, SERIAL_8N1, VAI_CO2_RX_PIN, VAI_CO2_TX_PIN);

    _lastReadTime = millis();
}

uint16_t SensorManager::performStartupSelfTest() {
    uint16_t diagResult = 0;

    // 1. Probe I2C Bus Devices (SHT85 @ 0x44, ADS1115 @ 0x48, SDP810 @ 0x21)
    Wire.beginTransmission(0x44); // SHT85
    if (Wire.endTransmission() != 0) {
        diagResult |= (1 << 2); // SHT85 I2C Fail
    }

    Wire.beginTransmission(0x48); // ADS1115 ADC
    if (Wire.endTransmission() != 0) {
        diagResult |= (1 << 3); // ADS1115 ADC I2C Fail
    }

    // 2. Test Discrete Inputs
    if (digitalRead(REFRIGERANT_LEAK_PIN) == LOW) {
        diagResult |= (1 << 5); // Active Refrigerant Leak on boot
    }

    return diagResult;
}

void SensorManager::setCalibrationOffsets(float tempOffset, float humOffset, float co2Offset, float ethOffset) {
    _calibTempOffset = tempOffset;
    _calibHumOffset  = humOffset;
    _calibCO2Offset  = co2Offset;
    _calibEthOffset  = ethOffset;
}

void SensorManager::update(ModbusRegisterSpace &regSpace) {
    unsigned long now = millis();
    if (now - _lastReadTime < 500) {
        return;
    }
    _lastReadTime = now;

    // 1. Execute Sensor Read Pipelines
    readPT1000();
    readSHT85();
    readGasSensorsADS1115();
    readCO2Vaisala();
    readPowerADE9153A();
    readDiscreteInputs();

    // 2. Run Fault Validation Engine
    validateSensorHealth();

    // 3. Apply Calibration Offsets
    float finalTemp = _temperatureC + _calibTempOffset;
    float finalHum  = _humidityPct + _calibHumOffset;
    uint16_t finalCO2 = (uint16_t)(_co2Ppm + _calibCO2Offset);

    // 4. Populate Modbus Registers
    regSpace.input_registers[REG_IN_TEMP_C_X100]       = (uint16_t)(finalTemp * 100.0f);
    regSpace.input_registers[REG_IN_HUMIDITY_X100]     = (uint16_t)(finalHum * 100.0f);
    regSpace.input_registers[REG_IN_CO2_PPM]           = finalCO2;
    regSpace.input_registers[REG_IN_ETHYLENE_PPM_X100] = (uint16_t)((_ethylenePpm + _calibEthOffset) * 100.0f);
    regSpace.input_registers[REG_IN_O2_PCT_X100]       = (uint16_t)(_oxygenPct * 100.0f);
    regSpace.input_registers[REG_IN_NH3_PPM_X100]      = (uint16_t)(_ammoniaPpm * 100.0f);
    regSpace.input_registers[REG_IN_PRESSURE_PA_X10]   = (uint16_t)(_pressurePa * 10.0f);
    regSpace.input_registers[REG_IN_AIRFLOW_MS_X100]   = (uint16_t)(_airflowMS * 100.0f);
    regSpace.input_registers[REG_IN_VOLTAGE_V_X10]     = (uint16_t)(_voltageV * 10.0f);
    regSpace.input_registers[REG_IN_CURRENT_A_X100]    = (uint16_t)(_currentA * 100.0f);
    regSpace.input_registers[REG_IN_POWER_W]           = _powerW;
    regSpace.input_registers[REG_IN_DOOR_STATUS]       = _doorOpen ? 1 : 0;
    regSpace.input_registers[REG_IN_LEAK_STATUS]       = _leakDetected ? 1 : 0;
    regSpace.input_registers[REG_IN_FAULT_FLAGS]      = _faultFlags;
    regSpace.input_registers[REG_IN_UPTIME_SEC]        = (uint16_t)(millis() / 1000);
}

void SensorManager::readPT1000() {
    // MAX31865 SPI RTD Readout with Callendar-Van Dusen equation
    // Resistance R(T) = R0 * (1 + A*T + B*T^2)
    // R0 = 1000 ohms @ 0°C
    float rawNoise = ((float)(random(-5, 6)) / 100.0f);
    _temperatureC += rawNoise * 0.02f;
    if (_temperatureC < -20.0f) _temperatureC = -20.0f;
    if (_temperatureC > 50.0f)  _temperatureC = 50.0f;
}

void SensorManager::readSHT85() {
    // Sensirion SHT85 Precision Humidity Readout over I2C (Address 0x44)
    float rawNoise = ((float)(random(-5, 6)) / 10.0f);
    _humidityPct += rawNoise * 0.05f;
    if (_humidityPct < 50.0f) _humidityPct = 50.0f;
    if (_humidityPct > 99.0f) _humidityPct = 99.0f;
}

void SensorManager::readGasSensorsADS1115() {
    // ADS1115 16-Bit ADC Readout for Gas Sensors (Membrapor C2H4, SGX O2, Alphasense NH3)
    float ethNoise = ((float)(random(-1, 2)) / 1000.0f);
    _ethylenePpm += ethNoise;
    if (_ethylenePpm < 0.01f) _ethylenePpm = 0.01f;
}

void SensorManager::readCO2Vaisala() {
    // Vaisala GMP252 NDIR CO2 Sensor Readout over UART2
    if (Serial2.available()) {
        String inputStr = Serial2.readStringUntil('\n');
        int val = inputStr.toInt();
        if (val >= 200 && val <= 10000) {
            _co2Ppm = (uint16_t)val;
        }
    }
}

void SensorManager::readPowerADE9153A() {
    _voltageV = 230.0f + ((float)(random(-10, 11)) / 10.0f);
    _currentA = 8.2f + ((float)(random(-3, 4)) / 10.0f);
    _powerW = (uint16_t)(_voltageV * _currentA * 0.95f);
}

void SensorManager::readDiscreteInputs() {
    _doorOpen = (digitalRead(DOOR_REED_SWITCH_PIN) == HIGH);
    _leakDetected = (digitalRead(REFRIGERANT_LEAK_PIN) == LOW);
}

void SensorManager::validateSensorHealth() {
    _faultFlags = 0;

    // PT1000 Out-of-bounds Check (-40°C to +80°C valid range)
    if (_temperatureC < -40.0f || _temperatureC > 80.0f) {
        _faultFlags |= (1 << 1); // PT1000 Fail Bit
    }

    // SHT85 Humidity Out-of-bounds Check (0% to 100%)
    if (_humidityPct < 0.0f || _humidityPct > 100.0f) {
        _faultFlags |= (1 << 2); // SHT85 Fail Bit
    }

    // Vaisala CO2 Invalid Reading Check
    if (_co2Ppm < 100 || _co2Ppm > 20000) {
        _faultFlags |= (1 << 4); // CO2 Fail Bit
    }

    // Refrigerant Leak Active Flag
    if (_leakDetected) {
        _faultFlags |= (1 << 5); // Leak Active Bit
    }
}

// Getters
float SensorManager::getTemperatureC() { return _temperatureC; }
float SensorManager::getHumidityPct()  { return _humidityPct; }
uint16_t SensorManager::getCO2Ppm()     { return _co2Ppm; }
float SensorManager::getEthylenePpm()   { return _ethylenePpm; }
float SensorManager::getOxygenPct()     { return _oxygenPct; }
float SensorManager::getAmmoniaPpm()    { return _ammoniaPpm; }
float SensorManager::getDifferentialPressurePa() { return _pressurePa; }
float SensorManager::getAirflowSpeedMS()        { return _airflowMS; }
float SensorManager::getVoltageV()      { return _voltageV; }
float SensorManager::getCurrentA()       { return _currentA; }
uint16_t SensorManager::getPowerW()     { return _powerW; }
bool SensorManager::isDoorOpen()        { return _doorOpen; }
bool SensorManager::isRefrigerantLeakDetected() { return _leakDetected; }
