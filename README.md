# paramotor

Firmware for a STM32 Nucleo-G431KB that sits between an OpenPPG SP140 V2
controller and an ANT BMS, reading battery telemetry over CAN and (later)
bridging the ESC serial line with cell-voltage data injected.

## Status

**Phase 1 — BMS read + log over USB serial.** Bring up FDCAN1 at 250 kbps,
decode the two ANT BMS basic-info messages, and print them over the
ST-LINK virtual COM port at 115200 baud.

Phase 2 (planned) — ESC ↔ Controller UART passthrough, with high/low cell
voltage injected into ESC packets so the V2 controller can display them
without speaking CAN.

## Hardware

- STM32 Nucleo-G431KB (Nucleo-32 form factor, STM32G431KBU6, 170 MHz cap; we
  run at 144 MHz for clean USB-clock derivation)
- SN65HVD230 (or equivalent 3.3 V CAN transceiver)
- ANT BMS B24ZHE1TCB170A14 — CAN bus, 250 kbps, 29-bit IDs, source address 0xF4
- 120 Ω termination at the transceiver end of the bus

See [docs/wiring.md](docs/wiring.md) for the pinout and
[docs/ant-bms-protocol.md](docs/ant-bms-protocol.md) for the message format.

## Build

```sh
pip install platformio
cd firmware
pio run                  # build
pio run -t upload        # flash via ST-LINK
pio device monitor       # 115200 8N1, ST-LINK VCP
```

## Why G431 instead of L432?

The L432KC has bxCAN and USB FS sharing PA11/PA12 — pick one, not both.
The G431 places FDCAN on PB8/PB9, separate from the USB pins, so the
chip can do CAN + native USB CDC at the same time. We keep one logging
channel through the ST-LINK VCP, and USB CDC is available as a backup
if the VCP ever breaks (which it did on our first L432KC board).

The trade-off: PB8 is the user LED LD2 on the Nucleo-G431KB, so no
on-board user LED when FDCAN is enabled.
