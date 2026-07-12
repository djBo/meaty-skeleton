#include <stddef.h>
#include <stdint.h>

#include <kernel/uart.h>

void kernel_main(void) {
    uart_puts(" Hello, kernel World!\r\n");

    while (1)
        uart_putchar(uart_getchar());
}
