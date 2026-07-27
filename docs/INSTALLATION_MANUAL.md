# AgriQion Smart Cold Storage - Installation, Wiring & Deployment Manual

## 1. System Requirements & Hardware Parts List

- **Raspberry Pi Gateway**: Raspberry Pi 5 (8GB RAM) or Compute Module 5, NVMe SSD (256GB+), Industrial 24V DC Power Supply, RS485 USB/HAT Transceiver module.
- **ESP32-S3 Chamber Node Controller**: ESP32-S3 Dev Board, MAX485/SP3485 RS485 Transceiver, MAX31865 SPI RTD Module, PT1000 Class A Sensor Probe, Sensirion SHT85 Module, Vaisala GMP252 CO₂ NDIR Sensor, ADS1115 16-Bit ADC Module, 8-Channel 24V Industrial Relay Board, ADE9153A Current Transformer.

---

## 2. Electrical Wiring & Connection Diagram

For complete terminal block schedules (TB-01 to TB-30), fuse rating tables (F1 to F10), cable wire gauges, power distribution architecture, and Mermaid schematics, consult [WIRING_DIAGRAM.md](file:///c:/work/cold/code/docs/WIRING_DIAGRAM.md).

### ESP32-S3 Pin Wiring Table
- **RS485 Transceiver**: TX -> GPIO17, RX -> GPIO18, DE/RE -> GPIO19, VCC -> 3.3V, GND -> GND.
- **PT1000 (MAX31865 SPI)**: CS -> GPIO10, SCK -> GPIO12, MISO -> GPIO13, MOSI -> GPIO11.
- **SHT85 & ADS1115 (I2C)**: SDA -> GPIO8, SCL -> GPIO9.
- **Vaisala GMP252 CO₂ (UART2)**: RX -> GPIO15, TX -> GPIO16.
- **Relay Control Outputs**: Compressor -> GPIO35, Evap Fan -> GPIO36, Condenser Fan -> GPIO37, Damper -> GPIO38, Humidifier -> GPIO39, Heater -> GPIO41, Siren -> GPIO42.
- **Discrete Inputs**: Reed Door Switch -> GPIO3 (Internal Pullup), Refrigerant Leak -> GPIO4 (Internal Pullup).
- **Status LEDs**: Heartbeat LED -> GPIO21, Fault LED -> GPIO47.

---

## 3. Raspberry Pi Software Installation

```bash
# 1. Update system packages
sudo apt update && sudo apt upgrade -y
sudo apt install python3-pip python3-venv sqlite3 git -y

# 2. Clone repository to /opt/agriqion
sudo mkdir -p /opt/agriqion
sudo chown -R $USER:$USER /opt/agriqion
cd /opt/agriqion
git clone https://github.com/agriqion/agriqion-cold-storage.git .

# 3. Create Virtual Environment & Install Dependencies
cd /opt/agriqion/raspberry_pi_gateway
python3 -m venv venv
source venv/bin/activate
pip install -r requirements.txt

# 4. Configure & Start Systemd Services
sudo cp agriqion-gateway.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable agriqion-gateway.service
sudo systemctl start agriqion-gateway.service

# 5. Check Service Status
sudo systemctl status agriqion-gateway.service
```

---

## 4. Troubleshooting Guide

1. **RS485 Communication Errors / CRC Failures**:
   - Check A(+) and B(-) polarity on RS485 twisted pair.
   - Verify 120Ω termination resistors are present at both ends of the RS485 bus line.
   - Ensure common signal ground (GND) is connected across all nodes.
2. **Compressor Short-Cycle Protection Delay**:
   - The compressor relay will not energize if less than 300 seconds (5 minutes) have elapsed since the last compressor trip. This is expected behavior (`STATE_SHORT_CYCLE_DELAY`).
3. **Autonomous Mode Triggered**:
   - If Heartbeat LED pulses slowly (0.2Hz), the node has lost RS485 communication with the Gateway for over 60 seconds and is running thermostatic local control.

---

## 5. Production Deployment Guide

For full step-by-step production deployment, systemd service configuration, environment variable management, API server deployment, and post-deployment verification procedures, see the [DEPLOYMENT_GUIDE.md](file:///c:/work/cold/code/docs/DEPLOYMENT_GUIDE.md).

