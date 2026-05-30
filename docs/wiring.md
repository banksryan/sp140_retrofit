# Wiring

Target board: **NUCLEO-G431KB** (Nucleo-32 form factor, STM32G431KBU6).

## Phase 1 — BMS read only

| G431KB pin | Signal             | Connection                            |
|-----------:|--------------------|---------------------------------------|
| PB8        | FDCAN1_RX (AF9)    | Transceiver RXD                       |
| PB9        | FDCAN1_TX (AF9)    | Transceiver TXD                       |
| 3V3        | Vcc                | Transceiver Vcc                       |
| GND        | GND                | Transceiver GND **and** BMS CAN GND   |
| PA2        | USART2_TX (AF7)    | ST-LINK VCP RX — no external wiring   |
| PA3        | USART2_RX (AF7)    | ST-LINK VCP TX — no external wiring   |

**Bus side:**
- Transceiver CANH ↔ BMS CAN_H
- Transceiver CANL ↔ BMS CAN_L
- 120 Ω across CANH/CANL near the transceiver (the BMS has its own
  terminator at the other end of the bus, per the protocol doc)
- Tie G431KB GND to BMS GND — CAN is differential but still needs a
  common reference.

**Why these pins?** The G431KB Nucleo's user LED LD2 is on PB8 — same as
FDCAN1_RX. We sacrifice LD2 to get the FDCAN/USB pin separation that
this MCU offers. In exchange, PA11/PA12 stay free for native USB CDC, so
we get a redundant logging channel if the ST-LINK VCP ever breaks again.

**Transceiver: SN65HVD230** (TI, ~$2). 3.3 V native, no level shifters
needed. Avoid MCP2551 (5 V Vcc, 5 V I/O). TJA1051 works but needs 5 V supply.

**Termination:** if the BMS has 120 Ω built in (most do), one more 120 Ω
across CANH/CANL on your transceiver side. Two terminators total.

## Phase 2 wiring (later, when adding the ESC bridge)

| G431KB pin | Signal             | Connection             |
|-----------:|--------------------|------------------------|
| PA9        | USART1_TX (AF7)    | Controller RX          |
| PA10       | USART1_RX (AF7)    | Controller TX          |
| PB10       | USART3_TX (AF7)    | ESC RX                 |
| PB11       | USART3_RX (AF7)    | ESC TX                 |

The G431 has USART1, USART2 (used by VCP), USART3, UART4, and LPUART1 —
plenty of UARTs for the ESC bridge.

Open item: ESC TTL voltage. SP140 V2 ESCs are typically 5 V serial. Most
G431 GPIOs are 5 V-tolerant on RX (the G431KB datasheet "FT" pins). TX
output is 3.3 V — usually that meets a 5 V part's high-input threshold,
but if the ESC misses bits we'll add a level shifter on the TX direction.

## ST-LINK VCP wiring (informational)

Per UM2397, the NUCLEO-G431KB's ST-LINK VCP is wired to USART2 on PA2 and
PA3 by default. **No solder bridges to touch.** Different from the L432KC
Nucleo, which used PA15 (AF3) for RX.

## USB CDC (optional, not enabled in phase 1 firmware)

If we ever need a logging channel independent of the ST-LINK, native USB
CDC is available:

| G431KB pin | Signal       |
|-----------:|--------------|
| PA11       | USB_DM (AF10)|
| PA12       | USB_DP (AF10)|

These do **not** conflict with FDCAN1 on PB8/PB9 — that's the whole point
of moving to the G431.
