#include <stdio.h>

#if defined(__is_exodus_kernel)
#include <kernel/uart.h>
#include <arch/i386/tty.h>
#endif

int putchar(int ic) {
#if defined(__is_exodus_kernel)
	char c = (char) ic;
	uart_putchar((unsigned char) ic);
	terminal_write(&c, sizeof(c));
#else
	// TODO: Implement stdio and the write system call.
#endif
	return ic;
}
