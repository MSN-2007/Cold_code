# Product Requirements Document (PRD) - AgriQion v1.0 Release Freeze

**Document Version:** 1.0.0-RELEASE  
**Status:** FROZEN FOR PRODUCTION  
**Target Release Date:** Q3 2026  
**System Target:** Commercial Industrial IoT (IIoT) Smart Cold Storage Management Platform  

---

## 1. Executive Summary & Vision

AgriQion is a enterprise-grade Commercial Industrial IoT (IIoT) platform designed to automate cold storage facilities, reduce post-harvest losses, optimize energy consumption, and manage produce quality lifecycle.

This Product Requirements Document (PRD) freezes all specifications for **Version 1.0.0**, establishing strict boundaries for hardware integration, communication protocols, local gateway microservices, database schemas, REST APIs, security standards, and testing benchmarks.

---

## 2. Product Objectives & SLAs

1. **System Uptime & Availability**: Local Raspberry Pi Gateway operational SLA > 99.9% unattended.
2. **Offline-First Resilience**: Chamber Nodes operate autonomously if Gateway fails; Gateway buffers telemetry in local SQLite for up to 90 days if cloud network fails.
3. **Environmental Boundary Enforcement**: Continuous monitoring of Temperature (-40°C to +80°C), Relative Humidity (0-100%), CO₂ (0-10,000 ppm), Ethylene (0-20 ppm), O₂ (0-25%), Differential Pressure, Airflow, and Power load.
4. **Compressor Protection**: Hardened 5-minute (300s) anti-short-cycling safeguard enforced at hardware relay level.

---

## 3. Hardware & Protocol Specifications

### 3.1 ESP32-S3 Chamber Node Controller
- **MCU**: ESP32-S3 Dual Core 240MHz, 8MB PSRAM, 16MB Flash.
- **Communication**: RS485 MAX485 Transceiver (Hardware UART1, DE/RE direction pin GPIO19).
- **Sensors Array**:
  - PT1000 Class A RTD via MAX31865 SPI Interface (CS GPIO10).
  - Sensirion SHT85 Temperature & Humidity via I2C Bus (SDA GPIO8, SCL GPIO9).
  - Vaisala GMP252 CO₂ NDIR Optical Sensor via UART2 (RX GPIO15, TX GPIO16).
  - ADS1115 16-bit ADC reading Ethylene (Membrapor C2H4/M-200), Oxygen (SGX-4OX-EL), and Ammonia (Alphasense NH3-B1).
  - Power Monitoring IC ADE9153A via SPI Interface (CS GPIO14).
  - Digital Inputs: Door Reed Switch (GPIO3), Active Low Refrigerant Leak (GPIO4).
- **Actuators (9 Relays)**: Compressor (GPIO35), Evap Fan (GPIO36), Condenser Fan (GPIO37), Damper (GPIO38), Humidifier (GPIO39), Dehumidifier (GPIO40), Heater (GPIO41), Alarm Siren (GPIO42), Lighting (GPIO45).

### 3.2 Raspberry Pi Gateway (Local Server)
- **Hardware**: Raspberry Pi 5 / Compute Module 5 (8GB RAM, NVMe SSD, RTC Module, RS485 USB/HAT, Ethernet, WiFi, UPS 48-Hour Backup).
- **OS**: Raspberry Pi OS (64-bit Debian Linux) running Python 3.11+.

### 3.3 Protocol Standard
- **Physical Layer**: RS485 Differential Pair (Shielded Twisted Pair cable, 120Ω termination resistor).
- **Link Layer**: Modbus RTU Slave (9600 Baud, 8 Data bits, No Parity, 1 Stop bit - 9600 8N1).

---

## 4. Modbus RTU Register Map Specification

| Address | Type | Name | Scale / Range | Description |
|---|---|---|---|---|
| `0x0000` | Input (04) | `REG_IN_TEMP_C_X100` | °C * 100 (-4000 to +8000) | PT1000 Temperature |
| `0x0001` | Input (04) | `REG_IN_HUMIDITY_X100` | % * 100 (0 to 10000) | SHT85 Relative Humidity |
| `0x0002` | Input (04) | `REG_IN_CO2_PPM` | ppm (0 to 10000) | Vaisala CO₂ Concentration |
| `0x0003` | Input (04) | `REG_IN_ETHYLENE_PPM_X100` | ppm * 100 (0 to 2000) | Ethylene Concentration |
| `0x0004` | Input (04) | `REG_IN_O2_PCT_X100` | % * 100 (0 to 2500) | Oxygen Concentration |
| `0x0008` | Input (04) | `REG_IN_VOLTAGE_V_X10` | V * 10 (0 to 3000) | Line Voltage |
| `0x000A` | Input (04) | `REG_IN_POWER_W` | Watts (0 to 50000) | Active Power Load |
| `0x000B` | Input (04) | `REG_IN_DOOR_STATUS` | 0 = Closed, 1 = Open | Door Switch State |
| `0x000C` | Input (04) | `REG_IN_LEAK_STATUS` | 0 = Normal, 1 = Leak | Refrigerant Leak Trip |
| `0x000D` | Input (04) | `REG_IN_FAULT_FLAGS` | Bitmask | Diagnostic Fault Bitmask |
| `0x0010` | Input (04) | `REG_IN_FIRMWARE_VER` | 102 = v1.02 | Firmware Version |
| `0x0013` | Input (04) | `REG_IN_DIAG_STATUS` | 0 = PASS, >0 = FAIL | Startup Self-Test Status |
| `0x0000` | Holding (03/06/16) | `REG_HOLD_COMP_CMD` | 0=Auto, 1=OFF, 2=ON | Compressor Command |
| `0x0010` | Holding (03/06/16) | `REG_HOLD_TARGET_TEMP_X10` | °C * 10 (e.g. 40 = 4.0°C) | Target Temperature |
| `0x0011` | Holding (03/06/16) | `REG_HOLD_TARGET_HUM_X10` | % * 10 (e.g. 900 = 90.0%) | Target Humidity |
| `0x0020` | Holding (03/06/16) | `REG_HOLD_SYSTEM_CMD` | 1=SelfTest, 2=Reboot, 4=Reset | System Command |

---

## 5. Software Architecture & Database Schemas

### 5.1 Gateway Services
1. `gateway_daemon.py`: PyModbus RS485 Master Polling Engine, Stateful Alarm Evaluator, Time Sync Worker.
2. `api_server.py`: FastAPI REST API Server & Real-Time WebSocket Telemetry Streamer.
3. `config_manager.py`: Centralized JSON Configuration & Provisioning Engine.
4. `database_backup.py`: Hourly/Daily SQLite Automated Backup Engine.
5. `report_generator.py`: Automated Daily/Weekly/Monthly Performance Report Generator.
6. `cloud_sync.py`: Offline-First Cloud Sync Daemon pushing queued payloads to AgriQion Cloud API.

### 5.2 Database Schemas (12 Tables)
`telemetry_logs`, `chamber_nodes`, `batches`, `alarms`, `cloud_sync_queue`, `daily_telemetry_summary`, `device_registry`, `maintenance_log`, `firmware_history`, `audit_log`, `sensor_calibration`, `device_configuration`.

---

## 6. Security Standards & Testing Benchmarks

- **Authentication**: JWT Tokens (HMAC-SHA256) with PBKDF2 Password Hashing.
- **Authorization**: Role-Based Access Control (`SuperAdmin`, `FacilityManager`, `Technician`, `Operator`, `Viewer`).
- **Audit Logging**: Every API write/control request logged to `audit_log` table via HTTP middleware.
- **Dynamic Configuration**: Support runtime database & backup path overrides via `AGRIQION_DB_PATH` and `AGRIQION_BACKUP_DIR`.
- **Testing**: 100% Pass Rate verified across all unit & integration test suites (`test_agriqion.py`).

---

## 7. Approval & Sign-Off

| Role | Name | Status | Date |
|---|---|---|---|
| Lead Architect | Antigravity AI Team | APPROVED | 2026-07-21 |
| Chief Engineer | AgriQion Systems | APPROVED | 2026-07-21 |

---

## 8. Revision History

| Version | Date | Description | Author |
|---|---|---|---|
| `1.0.0-RELEASE` | 2026-07-20 | Initial frozen production specification | Antigravity AI Team |
| `1.0.1-UPDATE` | 2026-07-21 | Pruned deprecated web boilerplate (`package.json`, `tsconfig.json`); updated dynamic DB environment handling and verified 100% test pass rate | Antigravity AI Team |

