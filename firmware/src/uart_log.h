#pragma once

#include "stm32g4xx_hal.h"

void Log_Init(void);
void log_printf(const char *fmt, ...);

extern UART_HandleTypeDef huart2;
