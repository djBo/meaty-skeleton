#include <stdio.h>

#if defined(__is_exodus_kernel)
#include <arch/i386/keyboard.h>
#endif

int getchar() {
#if defined(__is_exodus_kernel)
	return keyboard_getch();
#else
	// TODO: Implement stdio and the write system call.
#endif
	return 0;
}
