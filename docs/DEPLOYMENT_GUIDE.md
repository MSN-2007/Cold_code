# AgriQion Smart Cold Storage - Industrial Production Deployment Guide

**Document Version:** 1.0.1  
**Target Architecture:** Commercial IIoT (Raspberry Pi Gateway + ESP32-S3 Chamber Nodes)  

---

## 1. Overview & Deployment Objectives

This guide provides step-by-step production deployment instructions for the AgriQion Smart Cold Storage System. Follow these procedures to deploy the local Raspberry Pi Gateway microservices, flash the ESP32-S3 chamber node firmware, configure Systemd daemons, and verify hardware communication over RS485 Modbus RTU.

---

## 2. Hardware & Network Prerequisites

### 2.1 Hardware Requirements
- **Raspberry Pi Gateway**: Raspberry Pi 5 / CM5 (8GB RAM, NVMe SSD 256GB+, RS485 USB adapter `/dev/ttyUSB0` or RS485 HAT).
- **ESP32-S3 Chamber Controllers**: ESP32-S3 Dual Core boards with MAX485/SP3485 transceiver modules, PT1000 RTDs (MAX31865), Sensirion SHT85, Vaisala GMP252 CO₂ sensors, ADS1115 ADC, and 8-channel relay module.
- **RS485 Field Bus**: Shielded Twisted Pair (STP) cable with 120Ω termination resistors at both bus ends.

### 2.2 Host Environment Setup
Ensure Debian/Raspberry Pi OS (64-bit) is installed with Python 3.11+ and system utilities.

---

## 3. ESP32-S3 Chamber Node Firmware Deployment

### 3.1 Firmware Flashing via Arduino CLI / IDE
1. Open the firmware project in `esp32_chamber_node/`.
2. Configure `config.h` for default target pins and baud rate (9600 8N1).
3. Compile and flash to each ESP32-S3 board:
   ```bash
   # Using Arduino CLI
   arduino-cli compile --fqbn esp32:esp32:esp32s3 esp32_chamber_node/
   arduino-cli upload -p /dev/ttyACM0 --fqbn esp32:esp32:esp32s3 esp32_chamber_node/
   ```

### 3.2 Modbus Slave Address Provisioning
- Each ESP32 node defaults to slave address `1`.
- Set unique Modbus slave addresses (1 to 247) per chamber using Modbus FC06 holding register write to `0x001F` (`REG_HOLD_MODBUS_ADDRESS`), or via EEPROM provisioning.

---

## 4. Raspberry Pi Gateway Service Deployment

### 4.1 Directory & Virtual Environment Provisioning
Execute the following on the Raspberry Pi Gateway:

```bash
# 1. Create deployment directory structure
sudo mkdir -p /opt/agriqion /var/lib/agriqion /var/log/agriqion
sudo chown -R pi:pi /opt/agriqion /var/lib/agriqion /var/log/agriqion

# 2. Copy gateway source code
cp -r raspberry_pi_gateway/* /opt/agriqion/

# 3. Initialize Python Virtual Environment
cd /opt/agriqion
python3 -m venv venv
source venv/bin/activate

# 4. Install production dependencies
pip install --upgrade pip
pip install -r requirements.txt
```

### 4.2 Environment Variable Configuration
Configure the environment variables in `/etc/agriqion/environment` or pass via systemd:

```env
AGRIQION_DB_PATH=/var/lib/agriqion/agriqion_gateway.db
AGRIQION_BACKUP_DIR=/var/lib/agriqion/backups
AGRIQION_REPORTS_DIR=/var/lib/agriqion/reports
AGRIQION_JWT_SECRET=production_super_secret_jwt_key_replace_me
MODBUS_SERIAL_PORT=/dev/ttyUSB0
MODBUS_BAUD_RATE=9600
```

### 4.3 Systemd Service Configuration
Install and start the production service daemon:

```bash
# Copy systemd unit file
sudo cp /opt/agriqion/agriqion-gateway.service /etc/systemd/system/

# Reload systemd manager configuration
sudo systemctl daemon-reload

# Enable automatic boot launch
sudo systemctl enable agriqion-gateway.service

# Start the gateway daemon
sudo systemctl start agriqion-gateway.service

# Verify service status
sudo systemctl status agriqion-gateway.service
```

---

## 5. API Server Deployment

To run the FastAPI REST server and WebSocket streamer under Uvicorn in production:

```bash
# Manual launch / systemd service start for FastAPI
cd /opt/agriqion
source venv/bin/activate
uvicorn api_server:app --host 0.0.0.0 --port 8000 --workers 2
```

---

## 6. Post-Deployment Verification & Health Checks

### 6.1 Run Automated Unit & Integration Tests
Verify database, security, and protocol mechanics:
```bash
cd /opt/agriqion
source venv/bin/activate
python -m unittest discover -s tests
```

### 6.2 Trigger Modbus Node Scanner
Verify discovery of RS485 chamber nodes:
```bash
python -c "import node_scanner; print(node_scanner.scan_modbus_bus())"
```

### 6.3 Test REST API & Health Endpoints
```bash
curl -s http://localhost:8000/api/v1/system/status
curl -s http://localhost:8000/api/v1/telemetry/latest
```

---

## 7. Backup & Maintenance Procedures

- **Database Backups**: Managed automatically by `database_backup.py` snapshots saved to `/var/lib/agriqion/backups`.
- **Manual Database Backup**:
  ```bash
  python -c "import database_backup; database_backup.create_database_backup('manual')"
  ```
- **Log Inspection**:
  ```bash
  journalctl -u agriqion-gateway.service -f -n 100
  ```
