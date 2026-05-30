#include "console.h"
#include "uart_log.h"
#include "bms.h"
#include "stm32g4xx_hal.h"
#include <string.h>
#include <stdbool.h>

#define LINE_BUF_SZ 64

static volatile char    line_buf[LINE_BUF_SZ];
static volatile uint8_t line_len   = 0;
static volatile bool    line_ready = false;
static uint8_t          rx_byte;

void Console_Init(void)
{
    HAL_NVIC_SetPriority(USART2_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
    HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
}

// Called by HAL from the log UART's ISR. Keep this short.
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART2) {
        return;
    }

    const char c = (char)rx_byte;

    if (c == '\r' || c == '\n') {
        if (line_len > 0 && !line_ready) {
            line_buf[line_len] = '\0';
            line_ready = true;
        }
    } else if (c == '\b' || c == 0x7F) {
        if (line_len > 0) {
            line_len--;
        }
    } else if (!line_ready && line_len < LINE_BUF_SZ - 1) {
        line_buf[line_len++] = c;
    }
    // If line_ready is true, drop incoming chars until main loop consumes
    // the line. Avoids races on line_buf with a single-byte ring.

    HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
}

static void handle_command(const char *cmd)
{
    if (cmd[0] == '\0') {
        return;
    }
    if (strcmp(cmd, "ping") == 0) {
        log_printf("pong\r\n");
    } else if (strcmp(cmd, "version") == 0) {
        log_printf("paramotor v0.1 (build " __DATE__ " " __TIME__ ")\r\n");
    } else if (strcmp(cmd, "stats") == 0) {
        bms_print_state();
    } else if (strcmp(cmd, "help") == 0) {
        log_printf("commands: ping version stats help\r\n");
    } else {
        log_printf("err: unknown command '%s' (try 'help')\r\n", cmd);
    }
}

void Console_Poll(void)
{
    if (!line_ready) {
        return;
    }

    // Snapshot the line under a brief IRQ lock so the ISR can't append while
    // we're copying. The line is short enough that this is cheap.
    char snap[LINE_BUF_SZ];
    __disable_irq();
    memcpy(snap, (const void *)line_buf, line_len + 1);
    line_len   = 0;
    line_ready = false;
    __enable_irq();

    handle_command(snap);
}
