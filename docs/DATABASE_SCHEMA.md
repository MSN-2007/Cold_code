# AgriQion Gateway SQLite 3 Database Schema (v1.02)

**Database File Path:** `/var/lib/agriqion/agriqion_gateway.db` (or `./agriqion_gateway.db` fallback)  
**Storage Engine:** SQLite 3 with Thread-Safe Connection Pooling & WAL (Write-Ahead Logging)  

---

## Table Structure Summary (12 Tables)

1. **`telemetry_logs`**: High-frequency environmental, electrical, and actuator snapshots (Timestamp, Node ID, Temp, Hum, CO2, C2H4, O2, NH3, Pressure, Airflow, Voltage, Current, Power, Door, Leak, Compressor State).
2. **`chamber_nodes`**: Registered chamber node hardware registry (Node ID, Name, Modbus Address, Status, Last Seen, FW Ver, Packet Loss %, Latency ms, CRC errors, Setpoints).
3. **`batches`**: Active agricultural produce batches (Batch ID, Chamber ID, Crop Type, Quantity kg, Entry Date, Expected Exit Date, Target Temp/Hum/CO2, Health Score, Status).
4. **`alarms`**: De-duplicated stateful alarms (ID, Timestamp, Resolved At, Node ID, Severity, Alarm Code, Message, Status, Acknowledged).
5. **`cloud_sync_queue`**: Offline buffer queue for cloud synchronization (ID, Created At, Endpoint, Payload, Synced).
6. **`daily_telemetry_summary`**: Aggregated daily stats (Date Str, Node ID, Avg/Min/Max Temp, Avg Hum, Max CO2, Total kWh).
7. **`device_registry`**: Device provisioning records (Device UUID, Serial Number, HW Rev, FW Ver, Mfg Date, Calibration Date, Customer ID, Site ID, Chamber ID).
8. **`maintenance_log`**: Equipment lifecycle metrics (Log ID, Node ID, Compressor Hours, Fan Hours, Relay Cycles, Filter Replaced Date, Service Notes).
9. **`firmware_history`**: Firmware update log (ID, Node ID, Old Ver, New Ver, Installed At, SHA256 Hash, Rollback Target).
10. **`audit_log`**: Immutability audit trail for security (ID, Timestamp, User, Role, IP Address, Action, Endpoint, Status Code).
11. **`sensor_calibration`**: Sensor factory & field calibration constants (ID, Node ID, Sensor Type, Slope, Intercept, Temp Offset, Hum Offset, CO2 Offset, Calibrated By, Calibrated At).
12. **`device_configuration`**: System JSON configuration versioning (Config ID, Version, Payload JSON, Active Flag, Updated At).
