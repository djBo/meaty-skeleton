#include <kernel/fpu.h>

void fpu_init(void) {
	asm("ldr r0, =(0xF << 20)");
	asm("mcr p15, 0, r0, c1, c0, 2");
	asm("MOV r3, #0x40000000");
}
