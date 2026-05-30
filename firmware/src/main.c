#include "stm32g4xx_hal.h"
#include "clock.h"
#include "uart_log.h"
#include "can_bus.h"
#include "bms.h"
#include "console.h"

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    Log_Init();

    log_printf("\r\n"
               "==========================================\r\n"
               " paramotor: ANT BMS reader\r\n"
               " STM32G431KB @ 144 MHz, FDCAN @ 250 kbps\r\n"
               " type 'help' for console commands\r\n"
               "==========================================\r\n");

    CAN_Init();
    Console_Init();
    log_printf("ready\r\n");

    uint32_t next_print = HAL_GetTick() + 2000;
    while (1) {
        Console_Poll();

        uint32_t now = HAL_GetTick();
        if ((int32_t)(now - next_print) >= 0) {
            next_print = now + 2000;
            // Periodic auto-print so the link stays observably alive even
            // before the BMS is hooked up. Run `stats` for an on-demand dump.
            bms_print_state();
        }
        __WFI();   // sleep until next interrupt (FDCAN RX, USART2 RX, SysTick)
    }
}
