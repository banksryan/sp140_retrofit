// Interrupt handlers. We override only the ones we need; the rest stay weak
// stubs from the HAL startup code.

#include "stm32g4xx_hal.h"
#include "uart_log.h"
#include "can_bus.h"

void SysTick_Handler(void)
{
    HAL_IncTick();
}

void FDCAN1_IT0_IRQHandler(void)
{
    HAL_FDCAN_IRQHandler(&hfdcan1);
}

void USART2_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart2);
}
