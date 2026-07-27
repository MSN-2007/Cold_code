# AgriQion Industrial IoT System & Microservice Architecture

## 1. High-Level Architecture Overview

The AgriQion Smart Cold Storage Platform follows a 3-Layer Industrial IIoT Architecture:

```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                                   AgriQion Cloud Platform                              │
│                           (Analytics, Multi-Site & Fleet Management)                   │
└───────────────────────────────────────────▲────────────────────────────────────────────┘
                                            │ HTTPS (cloud_sync.py)
                                            ▼
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                        Raspberry Pi Gateway (Local Facility Server)                    │
│                                                                                        │
│   ┌─────────────────────┐   ┌───────────────────────────┐   ┌──────────────────────┐   │
│   │   gateway_daemon    │   │      database.py          │   │      api_server      │   │
│   │ (PyModbus Master)   │───│ (12-Table SQLite 3 DB)    │───│  (FastAPI & WebSockets)  │
│   └──────────┬──────────┘   └─────────────▲─────────────┘   └──────────▲───────────┘   │
│              │                            │                            │               │
│              │                            │                            │               │
│   ┌──────────┴──────────┐   ┌─────────────┴─────────────┐   ┌──────────┴───────────┐   │
│   │   node_scanner.py   │   │     database_backup       │   │    config_manager    │   │
│   │  (Auto-Discovery)   │   │  (Automated Backups)      │   │  (JSON Provisioning) │   │
│   └─────────────────────┘   └───────────────────────────┘   └──────────────────────┘   │
└───────────────────────────────────────────┬────────────────────────────────────────────┘
                                            │ RS485 Field Bus (Modbus RTU 9600 8N1)
                                            ▼
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                              Chamber Nodes (ESP32-S3 Firmware)                         │
│                                                                                        │
│   Core 0: Modbus RTU Slave Engine, CRC16 Check, RS485 Watchdog & Comms                 │
│   Core 1: Sensor Sampling (PT1000, SHT85, ADS1115, CO2, Power) & Relay Safety Loop     │
└────────────────────────────────────────────────────────────────────────────────────────┘
```

---

## 2. Raspberry Pi Gateway Microservices

1. **`gateway_daemon.py`**:
   - Master RS485 polling daemon operating on thread pool.
   - Executes Modbus FC04 Read Input Registers every 1.5 seconds.
   - Evaluates stateful crop rules and updates chamber node health statistics.
2. **`api_server.py`**:
   - FastAPI REST web server exposing system metrics, node health, active alarms, batch tracking, and crop specifications.
   - Real-time WebSocket broadcasting (`/ws/telemetry`) powering the local **7-inch Industrial Capacitive Touch HMI Display Screen**.
   - Enforces JWT Authentication and Role-Based Access Control (RBAC).
3. **Gateway Hardware & Central Alarm Controller**:
   - **Local Touch HMI**: 7" DSI Capacitive Touch Screen displaying facility dashboard, setpoints, and live graphs.
   - **Central Master Alarm Siren & Strobe Driver**: Raspberry Pi GPIO22/GPIO23 triggering high-decibel 24V DC siren tower and strobe light upon critical alarms (e.g. refrigerant leak, severe temp breach).
4. **`config_manager.py`**:
   - Manages facility configuration, node provisioning, sensor calibration offsets, network setpoints, and factory reset routines.
5. **`database_backup.py`**:
   - Manages automated SQLite database snapshots (Hourly, Daily, Weekly) with retention pruning and compressed archive creation.
6. **`report_generator.py`**:
   - Generates automated daily, weekly, and monthly performance reports.
7. **`cloud_sync.py`**:
   - Manages offline-first data buffering and cloud payload uploading when internet connectivity is active.

---

## 3. ESP32-S3 Dual-Core Firmware Architecture

- **FreeRTOS Core 0 Task**: Modbus RTU Slave communication handling, CRC verification, MAX485 DE/RE direction switching, and 60-second gateway watchdog.
- **FreeRTOS Core 1 Task**: Sensor sampling (500ms intervals), Callendar-Van Dusen RTD math, ADC conversion, out-of-range health checks, compressor 5-minute anti-short-cycling delay enforcement, and autonomous fallback control loop.
