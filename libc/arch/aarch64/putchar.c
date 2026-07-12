#include <stdio.h>

#if defined(__is_exodus_kernel)
#include <kernel/uart.h>
//#include <kernel/fb.h>
#endif

int putchar(int ic) {
#if defined(__is_exodus_kernel)
    uart_putchar((unsigned char) ic);
    //fb_putchar((unsigned char) ic);
#else
	// TODO: Implement stdio and the write system call.
#endif
	return ic;
}
