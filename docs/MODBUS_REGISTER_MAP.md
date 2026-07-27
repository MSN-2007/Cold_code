# AgriQion Modbus RTU Register Specification (v1.02)

**Physical Layer:** RS485 Half-Duplex (MAX485/SP3485)  
**Baud Rate:** 9600 Baud  
**Framing:** 8 Data Bits, No Parity, 1 Stop Bit (8N1)  
**Slave Address Range:** 1 – 247 (Address 0 = Broadcast Write)  

---

## 1. Input Registers (Read-Only 16-bit Words, Function Code 0x04)

| Address | Hex | Register Name | Scale / Unit | Description |
|---|---|---|---|---|
| `0`  | `0x0000` | `REG_IN_TEMP_C_X100`       | °C * 100 | PT1000 Chamber Temperature |
| `1`  | `0x0001` | `REG_IN_HUMIDITY_X100`     | % * 100 | SHT85 Relative Humidity |
| `2`  | `0x0002` | `REG_IN_CO2_PPM`           | ppm | Vaisala GMP252 CO₂ |
| `3`  | `0x0003` | `REG_IN_ETHYLENE_PPM_X100` | ppm * 100 | ADS1115 Ethylene (C₂H₄) |
| `4`  | `0x0004` | `REG_IN_O2_PCT_X100`       | % * 100 | ADS1115 Oxygen (O₂) |
| `5`  | `0x0005` | `REG_IN_NH3_PPM_X100`      | ppm * 100 | ADS1115 Ammonia (NH₃) |
| `6`  | `0x0006` | `REG_IN_PRESSURE_PA_X10`   | Pa * 10 | Differential Pressure |
| `7`  | `0x0007` | `REG_IN_AIRFLOW_MS_X100`   | m/s * 100 | Airflow Velocity |
| `8`  | `0x0008` | `REG_IN_VOLTAGE_V_X10`     | V * 10 | AC Line Voltage |
| `9`  | `0x0009` | `REG_IN_CURRENT_A_X100`    | A * 100 | Load Current |
| `10` | `0x000A` | `REG_IN_POWER_W`           | Watts | ADE9153A Active Power |
| `11` | `0x000B` | `REG_IN_DOOR_STATUS`       | 0/1 | Door Switch State (0=Closed, 1=Open) |
| `12` | `0x000C` | `REG_IN_LEAK_STATUS`       | 0/1 | Refrigerant Leak Trip (0=Normal, 1=Leak) |
| `13` | `0x000D` | `REG_IN_FAULT_FLAGS`| Bitmask | Bit0=RS485, Bit1=PT1000, Bit2=SHT85, Bit3=ADC, Bit4=CO2, Bit5=Leak |
| `14` | `0x000E` | `REG_IN_COMP_STATE` | 0/1/2 | Compressor State (0=OFF, 1=ON, 2=Delay) |
| `15` | `0x000F` | `REG_IN_UPTIME_SEC` | Seconds | Node Uptime Counter |
| `16` | `0x0010` | `REG_IN_FIRMWARE_VER` | 102 | Firmware Version (v1.02) |
| `17` | `0x0011` | `REG_IN_HARDWARE_REV` | 200 | Hardware Revision (Rev 2.0) |
| `18` | `0x0012` | `REG_IN_BUILD_NUMBER` | Integer | Build Identifier (8842) |
| `19` | `0x0013` | `REG_IN_DIAG_STATUS` | Code | Boot Self-Test Result (0 = PASS) |
| `22` | `0x0016` | `REG_IN_COMP_RUN_HOURS` | Hours | Total Compressor Hours |
| `23` | `0x0017` | `REG_IN_FAN_RUN_HOURS` | Hours | Total Evaporator Fan Hours |
| `24` | `0x0018` | `REG_IN_RELAY_CYCLES` | Cycles | Total Relay Switching Operations |

---

## 2. Holding Registers (Read/Write 16-bit Words, Function Codes 0x03, 0x06, 0x10)

| Address | Hex | Register Name | Scale / Unit | Description |
|---|---|---|---|---|
| `0` | `0x0000` | `REG_HOLD_COMP_CMD` | 0/1/2 | Compressor Override (0=Auto, 1=Force OFF, 2=Force ON) |
| `1` | `0x0001` | `REG_HOLD_EVAP_FAN_CMD` | 0/1/2 | Evaporator Fan Override |
| `2` | `0x0002` | `REG_HOLD_COND_FAN_CMD` | 0/1/2 | Condenser Fan Override |
| `3` | `0x0003` | `REG_HOLD_DAMPER_POS_PCT` | 0 - 100% | Damper Opening Position |
| `16` | `0x0010` | `REG_HOLD_TARGET_TEMP_X10` | °C * 10 | Target Temperature Setpoint (e.g. 40 = 4.0°C) |
| `17` | `0x0011` | `REG_HOLD_TARGET_HUM_X10` | % * 10 | Target Humidity Setpoint (e.g. 900 = 90.0%) |
| `18` | `0x0012` | `REG_HOLD_MAX_CO2_PPM` | ppm | Max Allowable CO₂ Threshold |
| `24` | `0x0018` | `REG_HOLD_CALIB_TEMP_X100` | Signed °C * 100 | Temperature Calibration Offset |
| `28` | `0x001C` | `REG_HOLD_RTC_EPOCH_HIGH` | 16-bit Word | System Clock Sync Epoch (High) |
| `29` | `0x001D` | `REG_HOLD_RTC_EPOCH_LOW` | 16-bit Word | System Clock Sync Epoch (Low) |
| `31` | `0x001F` | `REG_HOLD_MODBUS_ADDRESS` | 1 - 247 | Modbus Slave Node Address |
| `32` | `0x0020` | `REG_HOLD_SYSTEM_CMD` | Integer | Command (1=SelfTest, 2=Reboot, 3=ResetCounters, 4=FactoryReset) |

---

## 3. Standard Modbus Exceptions

- **`0x01` (Illegal Function)**: Function code not supported.
- **`0x02` (Illegal Data Address)**: Address outside input/holding register boundaries.
- **`0x03` (Illegal Data Value)**: Value out of allowable register range.
