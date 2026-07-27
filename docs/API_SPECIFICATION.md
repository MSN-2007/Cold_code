# AgriQion Gateway REST & WebSocket API Specification (v1.02)

**Base URL:** `http://<gateway-ip>:8000/api/v1`  
**WebSocket Stream:** `ws://<gateway-ip>:8000/ws/telemetry`  
**Authentication:** JWT Bearer Token (`Authorization: Bearer <token>`)  

---

## 1. Authentication Endpoints

### `POST /auth/login`
- **Request Body**: `{"username": "admin", "password": "agriqion2026"}`
- **Response**: `{"access_token": "<jwt-token>", "token_type": "Bearer", "role": "SuperAdmin"}`

---

## 2. System Metrics & Node Health

### `GET /system/status`
- **Response**: `{"gateway_id": "AGRIQION-GW-8842", "status": "ONLINE", "uptime_seconds": 184290, "rs485_bus_status": "OK", "connected_nodes": 3, "ups_battery_pct": 98.5}`

### `GET /nodes/health`
- **Response**: List of nodes with latency ms, packet loss %, CRC error count, and last seen timestamp.

### `POST /nodes/scan`
- **Response**: Scans RS485 slave addresses 1-247 and returns discovered nodes.

---

## 3. Telemetry & Control Endpoints

### `GET /telemetry/latest?node_id=1`
- **Response**: Snapshot of temperature, humidity, CO₂, ethylene, pressure, power, and door state.

### `POST /control/relay`
- **Request Body**: `{"node_id": 1, "actuator": "compressor", "command": 2}`
- **Response**: `{"status": "SUCCESS", "node_id": 1, "actuator": "compressor", "command": 2}`

### `POST /control/setpoint`
- **Request Body**: `{"node_id": 1, "target_temp": 4.0, "target_humidity": 90.0, "max_co2": 1000}`
- **Response**: `{"status": "SUCCESS", "synced": true}`

---

## 4. Alarms & Batch Management

### `GET /alarms`
- **Response**: List of active stateful alarms.

### `POST /alarms/{alarm_id}/acknowledge`
- **Response**: Marks alarm as acknowledged.

---

## 5. Real-Time WebSocket Endpoint

### `WS /ws/telemetry`
- **Message Event Format**:
  ```json
  {
    "event": "TELEMETRY_UPDATE",
    "timestamp": 1774000000,
    "data": [ ... ]
  }
  ```
