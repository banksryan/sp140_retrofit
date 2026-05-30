// Minimal newlib syscalls — just enough to make printf() route to USART2.
// We use log_printf() in this codebase, so _write here is a fallback for any
// stray printf() or assert messages from the HAL.

#include "uart_log.h"
#include <sys/types.h>

int _write(int fd, const char *buf, int len)
{
    (void)fd;
    HAL_UART_Transmit(&huart2, (uint8_t *)buf, len, HAL_MAX_DELAY);
    return len;
}
