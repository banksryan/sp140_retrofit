#pragma once

#include "stm32g4xx_hal.h"

extern FDCAN_HandleTypeDef hfdcan1;

void CAN_Init(void);

// RX statistics — useful for "is anything on the bus?" debugging.
typedef struct {
    uint32_t frames_received;
    uint32_t frames_dropped;   // FIFO overrun, DLC mismatch, etc.
    uint32_t last_unknown_id;  // most recent ID we received but didn't decode
} CanStats;

extern volatile CanStats can_stats;
