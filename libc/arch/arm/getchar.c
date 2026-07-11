#include <stdio.h>

#if defined(__is_exodus_kernel)
#include <kernel/uart.h>
#endif

int getchar() {
#if defined(__is_exodus_kernel)
	return uart_getchar();
#else
	// TODO: Implement stdio and the write system call.
#endif
	return 0;
}
