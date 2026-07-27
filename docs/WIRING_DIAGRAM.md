# AgriQion Smart Cold Storage - System Circuit & Wiring Specification

**Document Version:** 1.1.0  
**System Architecture:** Raspberry Pi Gateway (Touch HMI & Central Siren) + ESP32-S3 Chamber Nodes  

---

## 1. System Electrical Architecture

The AgriQion Cold Storage System distributes responsibilities between the **Raspberry Pi Gateway** (acting as Central HMI, Master Controller & Site Alarm Annunciator) and **ESP32-S3 Chamber Nodes** (acting as Local Environmental Controller & Safety Logic units):

- **Raspberry Pi Gateway**:
  - Integrated **7-inch Industrial Capacitive Touch Screen HMI Display** powered via DSI / 5V DC supply.
  - Direct connection to **Site Master Alarm Siren & Flash Strobe Relay Drivers** (24V DC) driven by Gateway GPIOs.
  - USB/RS485 Master Transceiver interface connecting all field chamber nodes.
- **ESP32-S3 Chamber Nodes**:
  - Multi-sensor monitoring (PT1000 RTD, SHT85, CO₂, Ethylene, Oxygen, Ammonia, Refrigerant Leak).
  - 8-Channel Relay Driver output for local chamber machinery (Compressor, Evaporator Fan, Condenser Fan, Damper, Humidifier, Dehumidifier, Heater, Interior Lighting).
  - Telemetry reporting over RS485 Modbus RTU; alarm triggers transmitted to Gateway for site-wide siren activation.

---

## 2. Raspberry Pi Gateway Circuit & Pinout Specification

```
                     RASPBERRY PI GATEWAY HARDWARE ARCHITECTURE
                     
 ┌─────────────────────────────────────────────────────────────────────────────┐
 │                         Raspberry Pi 5 / CM5 (8GB)                          │
 │                                                                             │
 │ ┌───────────────────┐   ┌───────────────────────────┐   ┌─────────────────┐ │
 │ │  7" DSI Touch HMI │   │  Site Alarm Relay Module  │   │  RS485 Master   │ │
 │ │  (1024x600 Display│   │  (Siren, Strobe & Horn)   │   │  (USB / HAT)    │ │
 │ └─────────▲─────────┘   └─────────────▲─────────────┘   └────────▲────────┘ │
 └───────────┼───────────────────────────┼──────────────────────────┼──────────┘
             │ DSI Ribbon +              │ GPIO22, GPIO23,          │ USB /
             │ GPIO18 (PWM)              │ GPIO24 Output            │ UART1
             ▼                           ▼                          ▼
 ┌───────────────────────┐   ┌───────────────────────┐   ┌───────────────────┐
 │ Touchscreen Assembly  │   │ Industrial 24V Siren  │   │ Shielded RS485    │
 │ (Screen + Capacitive) │   │ & Strobe Light Tower  │   │ Field Bus Cable   │
 └───────────────────────┘   └───────────────────────┘   └───────────────────┘
```

### 2.1 Raspberry Pi Gateway GPIO Pin Allocation Table

| Raspberry Pi Pin | Signal Name | Direction | Function | Connected Device / Module |
|---|---|---|---|---|
| **Pin 1** | `+3.3V` | Output | 3.3V DC Power Rail | RS485 HAT Logic |
| **Pin 2** | `+5V` | Power Input | 5V DC / 5A Main Power Input | 24V-to-5V Step-Down Converter |
| **Pin 3** | `GPIO2 (SDA1)` | I2C | Smart UPS Monitoring SDA | UPS Management Controller |
| **Pin 5** | `GPIO3 (SCL1)` | I2C | Smart UPS Monitoring SCL | UPS Management Controller |
| **Pin 6** | `GND` | Ground | System Power Ground | Common Ground Bus Bar |
| **Pin 8** | `GPIO14 (TXD0)` | Output | RS485 Serial TX (Optional HAT) | MAX485 Transceiver Pin DI |
| **Pin 10** | `GPIO15 (RXD0)` | Input | RS485 Serial RX (Optional HAT) | MAX485 Transceiver Pin RO |
| **Pin 12** | `GPIO18 (PWM0)` | Output | Touch Screen Backlight PWM | 7" DSI Display PWM Brightness Pin |
| **Pin 15** | `GPIO22` | Output | **Master Siren Relay Control** | Relay Module IN1 (24V Siren) |
| **Pin 16** | `GPIO23` | Output | **Strobe Light Relay Control** | Relay Module IN2 (24V Strobe) |
| **Pin 18** | `GPIO24` | Output | **Aux Horn Relay Control** | Relay Module IN3 (Aux Horn) |
| **Pin 24** | `GPIO8 (CE0)` | Output | RS485 Direction Control (DE/RE) | MAX485 Transceiver DE/RE Pin |

---

## 3. Gateway Terminal Block Numbering Schedule (TB-GW-01 to TB-GW-12)

| Terminal # | Signal Name | Description | Voltage Level | Cable Spec / Color | Destination |
|---|---|---|---|---|---|
| **TB-GW-01** | `GW_AC_L` | Gateway AC Line Input | 230V AC | 14 AWG / Brown | F_GW1 Fuse (3A) |
| **TB-GW-02** | `GW_AC_N` | Gateway AC Neutral Input | 0V AC | 14 AWG / Blue | Neutral Bus Bar |
| **TB-GW-03** | `GW_PE` | Protective Earth Ground | 0V Earth | 14 AWG / Green-Yellow | Ground Stud |
| **TB-GW-04** | `+24V_GW` | Gateway 24V DC Bus (+) | +24V DC | 18 AWG / Red | Siren Relay Power Input |
| **TB-GW-05** | `GND_GW` | Gateway 24V DC Bus (-) | 0V DC | 18 AWG / Black | Power Supply Output (-) |
| **TB-GW-06** | `SIREN_OUT+` | **Alarm Siren Output (+)**| +24V DC (Switched) | 18 AWG / Red-White | Master Alarm Siren Tower |
| **TB-GW-07** | `SIREN_OUT-` | Alarm Siren Return (-) | 0V DC | 18 AWG / Black | Siren Return |
| **TB-GW-08** | `STROBE_OUT+`| **Alarm Strobe Output (+)**| +24V DC (Switched) | 18 AWG / Orange | Master Alarm Strobe Light |
| **TB-GW-09** | `STROBE_OUT-`| Alarm Strobe Return (-) | 0V DC | 18 AWG / Black | Strobe Return |
| **TB-GW-10** | `GW_RS485_A+`| Gateway RS485 Data A (+) | 0 to 5V Diff | 24 AWG STP / Orange-White | Field RS485 Bus Line A(+) |
| **TB-GW-11** | `GW_RS485_B-`| Gateway RS485 Data B (-) | 0 to 5V Diff | 24 AWG STP / Orange | Field RS485 Bus Line B(-) |
| **TB-GW-12** | `GW_RS485_SHLD`| RS485 Cable Shield | Earth GND | Cable Shield Drain | Earth Ground Stud |

---

## 4. ESP32-S3 Chamber Node Terminal Block Schedule (TB-CN-01 to TB-CN-26)

| Terminal # | Signal Name | Description | Voltage Level | Cable Spec / Color | Connected Module / Pin |
|---|---|---|---|---|---|
| **TB-CN-01** | `CN_AC_L` | 230V AC Line Input | 230V AC | 12 AWG / Brown | F1 Fuse Input (15A) |
| **TB-CN-02** | `CN_AC_N` | 230V AC Neutral Input | 0V AC | 12 AWG / Blue | AC Neutral Bus Bar |
| **TB-CN-03** | `CN_PE` | Protective Earth Ground | 0V Earth | 12 AWG / Green-Yellow | Enclosure Ground Stud |
| **TB-CN-04** | `+24V_CN` | 24V DC Auxiliary Output | +24V DC | 18 AWG / Red | Sensor Aux Power (+) |
| **TB-CN-05** | `GND_CN` | 24V DC Ground Return | 0V DC | 18 AWG / Black | Power Supply (-) |
| **TB-CN-06** | `CN_RS485_A+`| RS485 Differential A (+) | 0 to 5V Diff | 24 AWG STP / Orange-White | MAX485 Pin 6 (A) |
| **TB-CN-07** | `CN_RS485_B-`| RS485 Differential B (-) | 0 to 5V Diff | 24 AWG STP / Orange | MAX485 Pin 7 (B) |
| **TB-CN-08** | `CN_RS485_SHLD`| RS485 Shield Wire | Earth GND | Cable Shield | Floating / Insulated |
| **TB-CN-09** | `PT1000_F+` | PT1000 Force Current (+) | 3.3V Excite | 22 AWG Shielded / Red | MAX31865 Pin `F+` |
| **TB-CN-10** | `PT1000_S+` | PT1000 Sense Voltage (+) | <3.3V | 22 AWG Shielded / White | MAX31865 Pin `S+` |
| **TB-CN-11** | `PT1000_S-` | PT1000 Sense Voltage (-) | 0V Ref | 22 AWG Shielded / Black | MAX31865 Pin `S-` |
| **TB-CN-12** | `PT1000_F-` | PT1000 Force Current (-) | 0V Ref | 22 AWG Shielded / Black | MAX31865 Pin `F-` |
| **TB-CN-13** | `SHT85_SDA` | I2C Data (SHT85 & ADS1115)| 3.3V Logic | 24 AWG / Yellow | ESP32-S3 GPIO8 |
| **TB-CN-14** | `SHT85_SCL` | I2C Clock (SHT85 & ADS1115)| 3.3V Logic | 24 AWG / Green | ESP32-S3 GPIO9 |
| **TB-CN-15** | `CO2_TX` | Vaisala CO₂ Sensor TX | 3.3V UART | 24 AWG / Blue | ESP32-S3 GPIO15 (RX2) |
| **TB-CN-16** | `CO2_RX` | Vaisala CO₂ Sensor RX | 3.3V UART | 24 AWG / Purple | ESP32-S3 GPIO16 (TX2) |
| **TB-CN-17** | `DOOR_SW` | Door Reed Switch Input | 3.3V (Pullup) | 20 AWG / White | ESP32-S3 GPIO3 |
| **TB-CN-18** | `LEAK_TRIP` | Refrigerant Leak Trip Input | 3.3V (Pullup) | 20 AWG / Grey | ESP32-S3 GPIO4 |
| **TB-CN-19** | `RLY1_COMP` | Compressor Relay Output | 230V AC (Switched) | 14 AWG / Black | Relay 1 NO Contact |
| **TB-CN-20** | `RLY2_EFAN` | Evaporator Fan Output | 230V AC (Switched) | 16 AWG / Black | Relay 2 NO Contact |
| **TB-CN-21** | `RLY3_CFAN` | Condenser Fan Output | 230V AC (Switched) | 16 AWG / Black | Relay 3 NO Contact |
| **TB-CN-22** | `RLY4_DAMP` | Damper Actuator Output | 24V DC / 230V AC | 18 AWG / Red | Relay 4 NO Contact |
| **TB-CN-23** | `RLY5_HUM` | Humidifier Valve Output | 230V AC (Switched) | 18 AWG / Black | Relay 5 NO Contact |
| **TB-CN-24** | `RLY6_HEAT` | Defrost Heater Output | 230V AC (Switched) | 14 AWG / Red | Relay 6 NO Contact |
| **TB-CN-25** | `RLY7_AUX` | Auxiliary Chamber Relay | 24V DC / 230V AC | 20 AWG / Yellow | Relay 7 NO Contact |
| **TB-CN-26** | `RLY8_LIGHT`| Chamber Lighting Output | 230V AC (Switched) | 18 AWG / White | Relay 8 NO Contact |

---

## 5. Fuse Protection & Circuit Rating Schedule

### 5.1 Gateway Fuse Schedule
| Fuse ID | Circuit Protected | Voltage | Rating | Type | Wire Gauge | Failure Symptom |
|---|---|---|---|---|---|---|
| **F_GW1** | Gateway AC Supply | 230V AC | **3A** | Fast-Blow Glass | 14 AWG | Gateway complete shutdown |
| **F_GW2** | Touch Display Screen | 5V DC | **2.5A**| Fast-Blow Glass | 20 AWG | Touchscreen screen dark |
| **F_GW3** | Alarm Siren & Strobe Bus | 24V DC | **2A** | Fast-Blow Glass | 18 AWG | Site alarm siren silent |

### 5.2 Chamber Node Fuse Schedule
| Fuse ID | Circuit Protected | Voltage | Rating | Type | Wire Gauge | Failure Symptom |
|---|---|---|---|---|---|---|
| **F1** | Node AC Main Supply | 230V AC | **15A** | Slow-Blow Ceramic | 12 AWG | Chamber node shutdown |
| **F2** | 24V DC Relay/Sensor Bus | 24V DC | **3A** | Fast-Blow Glass | 18 AWG | Relay coils/sensors unpowered |
| **F3** | 5V DC Logic Supply | 5V DC | **2A** | Fast-Blow Glass | 20 AWG | ESP32 fail to boot |
| **F4** | Compressor Relay Line | 230V AC | **10A** | Slow-Blow Ceramic | 14 AWG | Compressor offline |
| **F5** | Evaporator Fan Line | 230V AC | **4A** | Fast-Blow Glass | 16 AWG | Evaporator fan offline |
| **F6** | Condenser Fan Line | 230V AC | **4A** | Fast-Blow Glass | 16 AWG | Condenser fan offline |
| **F7** | Electric Defrost Heater | 230V AC | **8A** | Slow-Blow Ceramic | 14 AWG | Defrost heater offline |
| **F8** | Humidifier / Dehumidifier | 230V AC | **3A** | Fast-Blow Glass | 18 AWG | Humidity control offline |

---

## 6. Complete System Schematics (Mermaid Diagrams)

### 6.1 Raspberry Pi Gateway HMI & Central Alarm Schematic

```mermaid
graph TD
    subgraph GW_POWER ["Gateway Power Subsystem"]
        GW_AC["230V AC Mains Input"] --> F_GW1["F_GW1 Fuse (3A)"]
        F_GW1 --> GW_PSU["24V DC DIN Rail Power Supply"]
        GW_PSU --> F_GW3["F_GW3 Fuse (2A)"] --> SIREN_BUS["24V DC Siren Power Bus"]
        GW_PSU --> GW_BUCK["24V -> 5V DC-DC Step Down Converter (5A)"]
        GW_BUCK --> F_GW2["F_GW2 Fuse (2.5A)"] --> PI_5V["Raspberry Pi 5V Power Input"]
    end

    subgraph GW_CORE ["Raspberry Pi Gateway Controller & HMI"]
        PI_5V --> PI_CORE["Raspberry Pi 5 / CM5 Core Engine"]
        PI_CORE <== "DSI Video + Touch I2C" ==> DISP["7 Inch Capacitive Touch HMI Screen"]
        PI_CORE -- "GPIO18 (PWM)" --> BACKLIGHT["Screen Backlight Brightness Control"]
        PI_CORE -- "GPIO22 (OUT)" --> SIREN_DRV["Siren Optocoupled Relay Driver"]
        PI_CORE -- "GPIO23 (OUT)" --> STROBE_DRV["Strobe Optocoupled Relay Driver"]
        PI_CORE <== "USB / UART" ==> RS485_GW["Gateway RS485 Master Transceiver"]
    end

    subgraph GW_OUTPUTS ["Site Master Alarm Annunciators"]
        SIREN_BUS --> SIREN_DRV --> MASTER_SIREN["Industrial Alarm Siren Tower (24V DC)"]
        SIREN_BUS --> STROBE_DRV --> MASTER_STROBE["High-Intensity Strobe Beacon (24V DC)"]
    end

    RS485_GW <== "RS485 Differential Field Bus (9600 8N1)" ==> FIELD_NODES["Chamber Nodes 1..N"]
```

### 6.2 ESP32 Chamber Node Field Controller Schematic

```mermaid
graph TD
    subgraph CN_POWER ["Chamber Node Power Subsystem"]
        CN_AC["230V AC Mains Input"] --> F1["F1 Fuse (15A)"]
        F1 --> CN_BUS_AC["230V AC Distribution Bus"]
        CN_BUS_AC --> CN_PSU["24V DC Power Supply"]
        CN_PSU --> F2["F2 Fuse (3A)"] --> CN_BUS_24V["24V DC Relay Coil Bus"]
        CN_BUS_24V --> CN_BUCK["24V -> 5V Converter"] --> F3["F3 Fuse (2A)"] --> ESP_5V["ESP32-S3 5V Input"]
    end

    subgraph CN_CORE ["ESP32-S3 Chamber Logic & Sensors"]
        ESP_5V --> ESP_CORE["ESP32-S3 Dual Core MCU"]
        ESP_CORE <== "SPI (CS:10)" ==> MAX31865["PT1000 RTD Sensor Module"]
        ESP_CORE <== "I2C (SDA:8, SCL:9)" ==> SHT85["Sensirion SHT85 Temp/Hum"]
        ESP_CORE <== "UART2 (RX:15, TX:16)" ==> CO2["Vaisala GMP252 CO2 Sensor"]
        ESP_CORE <-- "GPIO3" -- DOOR_SW["Door Reed Switch"]
        ESP_CORE <-- "GPIO4" -- LEAK_DET["Refrigerant Leak Trip Detector"]
        ESP_CORE <== "UART1 (TX:17, RX:18, DE:19)" ==> RS485_CN["MAX485 Slave Transceiver"]
    end

    subgraph CN_ACTUATORS ["Chamber Machinery Relays"]
        CN_BUS_AC --> F4["F4 (10A)"] --> RLY_COMP["Compressor Relay (GPIO35)"] --> COMP["Refrigeration Compressor"]
        CN_BUS_AC --> F5["F5 (4A)"] --> RLY_EFAN["Evaporator Fan Relay (GPIO36)"] --> EFAN["Evaporator Fan"]
        CN_BUS_AC --> F6["F6 (4A)"] --> RLY_CFAN["Condenser Fan Relay (GPIO37)"] --> CFAN["Condenser Fan"]
        CN_BUS_AC --> F7["F7 (8A)"] --> RLY_HEAT["Defrost Heater Relay (GPIO41)"] --> HEAT["Electric Heater"]
    end

    RS485_CN <== "RS485 Modbus Field Bus" ==> RS485_GW["Raspberry Pi Gateway"]
```
