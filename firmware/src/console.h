#pragma once

// Line-based command console on USART2 (ST-LINK VCP). Commands accepted:
//   ping     -> "pong"
//   version  -> firmware version + build timestamp
//   stats    -> calls bms_print_state()
//   help     -> command list
//
// Console_Init() arms an interrupt-driven RX. Console_Poll() must be called
// regularly from the main loop to handle any completed line.

void Console_Init(void);
void Console_Poll(void);
