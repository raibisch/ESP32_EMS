The Sungrow SG6.0RT belongs to Sungrow’s three-phase grid-connected string inverter family (SG3.0RT – SG20RT). Unlike the hybrid "SH" series, the SG6.0RT is a pure grid-tied inverter, meaning it has no physical battery connections and natively uses different register spaces.
The absolute master list of standard Modbus registers mapped for the SG6.0RT covers all functional parameters.
## Important Implementation Rules

* 
* Function Codes: Use FC04 for Input Registers (Read-Only) and FC03 / FC06 / FC16 for Holding Registers (Read-Write).
* Addressing Base: If your software uses 0-based addressing (e.g., Node-RED, Home Assistant), you must subtract 1 from the register address numbers shown below (e.g., 5016 becomes 5015).
* Endianness: Sungrow multi-register values (32-bit UINT32/INT32) use a Big-Endian format with a byte swap (uint32sw), meaning you parse them as high word first.
* 

------------------------------
## 1. Input Registers (Read-Only: Function Code 04)
These registers track real-time telemetry, string values, temperature, and current grid statistics.

| Register Address | Name | Data Type | Scale Factor | Unit | Description |
|---|---|---|---|---|---|
| 4999 | Device Type Code | UINT16 | 1 | - | Identifies the inverter series profile |
| 5000 | Nominal Output Power | UINT16 | 0.1 | kW | Total rated capacity (Returns 60 for 6.0kW) |
| 5002 | Daily Output Energy | UINT16 | 0.1 | kWh | Total energy generated today |
| 5003 | Total Output Energy | UINT32 | 0.1 | kWh | Accumulated lifetime energy generated |
| 5007 | Inside Temperature | INT16 | 0.1 | °C | Internal radiator/heat sink temperature |
| 5010/5012 | MPPT 1/2 Voltage | UINT16 | 0.1 | V | DC Input voltage for String 1/2 |
| 5011/5013 | MPPT 1/2 Current | UINT16 | 0.1 | A | DC Current for String 1/2 |
| 5016 | Total DC Power | UINT32 | 1 | W | Total raw input power |
| 5018-5020 | Grid Voltage (A,B,C) | UINT16 | 0.1 | V | AC Grid line voltage per phase |
| 5021-5023 | Grid Current (A,B,C) | UINT16 | 0.1 | A | AC Current output per phase |
| 5030 | Total Active Power | UINT32 | 1 | W | AC power delivered to grid/load |
| 5032 | Reactive Power | INT32 | 1 | Var | System reactive power levels |
| 5034 | Power Factor | INT16 | 0.001 | - | Active power efficiency ratio |
| 5035 | Grid Frequency | UINT16 | 0.1 | Hz | Current grid frequency |
| 5038 | Work State | UINT16 | 1 | - | 0: Run, 1: Stop, 2: Standby, 9: Fault |

------------------------------
## 2. Holding Registers (Read-Write: Function Codes 03 / 06 / 16)
These registers are used to control inverter settings and manage power constraints.

| Register Address | Name | Data Type | Scale Factor | Unit | Accepted Range / Options |
|---|---|---|---|---|---|
| 5000-5005 | System Time (Y/M/D/H/M/S) | UINT16 | 1 | - | Sets the internal calendar and clock |
| 5200 | Active Power Regulation | UINT16 | 1 | - | 0xAA: Enable curtailment, 0x55: Full Open |
| 5201 | Active Power Derating % | UINT16 | 0.1 | % | Adjust power ceiling (0–1000 = 0-100%) |
| 5202 | Active Power Derating Fixed | UINT16 | 0.1 | kW | Directly sets fixed power output (max 60 for 6kW) |

------------------------------
## Connection Notes

* 
* If using the WiNet-S dongle, communicate over Port 502. Ensure "Modbus TCP" is enabled in the iSolarCloud app.
* If daisy-chained to an SH10RT Hybrid system via RS485, query the Hybrid's IP on Slave ID 2.
* 

If setting this up in a specific system, you can find pre-formatted YAML or JSON for Home Assistant, ioBroker, or Node-RED.

