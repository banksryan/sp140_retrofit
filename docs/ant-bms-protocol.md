# ANT BMS CAN protocol — distilled

Source: `ant_bms.pdf` (B24ZHE1TCB170A14). Original is J1939-style for a
"pure electric micro vehicle" — we only care about the BMS-originated
frames.

## Bus parameters

- **Bit rate:** 250 kbps
- **Frame format:** 29-bit extended IDs (CAN 2.0B)
- **Byte order:** little-endian (Intel)
- **Termination:** 120 Ω at each end (BMS has one built in)

## ID layout

```
bits 28..26 : Priority (3 bits, 0..7)
bit  25     : Reserved (R) — 0
bit  24     : Data Page (DP) — 0
bits 23..16 : PF (PDU Format)        ← varies by message type
bits 15..8  : PS (destination addr)
bits 7..0   : SA (source addr)       ← always 0xF4 for BMS frames
```

The BMS always uses `SA = 0xF4`, so **one bxCAN filter with
`id=0x000000F4, mask=0x000000FF`** catches every BMS frame. We dispatch
by PF in software.

Addresses:

| Node  | Addr |
|-------|------|
| BMS   | 0xF4 |
| MCU   | 0xEF |
| DPLY  | 0x28 |
| CCS   | 0xE5 |
| BCA   | 0x50 |

## BMS-originated messages

### `0x18FF28F4` — Basic Info 1 (100 ms cycle)

PF = 0xFF, dest = DPLY.

| Byte | Field            | Encoding                                                  |
|-----:|------------------|-----------------------------------------------------------|
| 0    | Status bits      | bit0=cable, bit1=charging, bit2=power shortage, bit3=ready, bit4=discharge contactor, bit5=charge contactor |
| 1    | SOC              | 1 %/bit, 0..100                                           |
| 2    | Current low      | u16 LE, offset -5000, **0.1 A/bit** (negative = charging) |
| 3    | Current high     |                                                           |
| 4    | Pack voltage low | u16 LE, **0.1 V/bit**, 0..1000 V                          |
| 5    | Pack voltage high|                                                           |
| 6    | Fault level      | 0=none, 1=L1, 2=L2, 3=L3                                  |
| 7    | Fault code       | see fault table in PDF appendix                           |

### `0x18FE28F4` — Basic Info 2 (100 ms cycle) ← **the one we care about**

PF = 0xFE, dest = DPLY.

| Byte | Field             | Encoding                                       |
|-----:|-------------------|------------------------------------------------|
| 0    | Highest cell low  | u16 LE, **1 mV/bit**                           |
| 1    | Highest cell high |                                                |
| 2    | Lowest cell low   | u16 LE, **1 mV/bit**                           |
| 3    | Lowest cell high  |                                                |
| 4    | Highest temp      | offset -40, 1 °C/bit (raw 0..255 → -40..215 °C)|
| 5    | Lowest temp       | same                                           |
| 6    | Max discharge low | u16 LE, 0.1 A/bit                              |
| 7    | Max discharge high|                                                |

**This is the high/low cell voltage source for ESC packet injection.**

### `0x18C8..F8 28 F4` — Cell-voltage detail (500 ms)

PF iterates 0xC8..0xF8 (200..248). Each frame carries 4 cell voltages,
2 bytes each, u16 LE, 1 mV/bit. Cell index = `(PF - 0xC8) * 4 + n` for
n in 0..3.

### `0x18B4..C6 28 F4` — Temperature detail (500 ms)

PF iterates 0xB4..0xC6 (180..198). Each frame carries 8 probe temps,
1 byte each, offset -40, 1 °C/bit. Probe index = `(PF - 0xB4) * 8 + n`.

### `0x18FFE5F4` — Charging Demand (1000 ms, charging only)

Sent to charger. We ignore in flight.

## Fault codes (relevant subset)

| Code | Level | Meaning                          |
|-----:|------:|----------------------------------|
| 0    | none  | normal                           |
| 1    | L1    | severe over-temperature          |
| 2    | L1    | total V ultra-high               |
| 3    | L1    | total V ultra-low                |
| 4    | L1    | severe discharge overcurrent     |
| 5    | L1    | cell severe overvoltage          |
| 6    | L1    | cell severe undervoltage         |
| 7    | L1    | insulation resistance too low    |
| 21   | L2    | temp too high alarm              |
| 22   | L2    | temp too low alarm               |
| 23   | L2    | cell voltage high alarm          |
| 24   | L2    | cell voltage low alarm           |
| 25   | L2    | discharge undercurrent alarm     |
| 27   | L2    | SOC < 10%                        |
| 61   | L3    | SOC < 30%                        |
