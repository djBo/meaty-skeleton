#include <kernel/fpu.h>

#include <stddef.h>
#include <stdint.h>

static void set_fpu_cw(const uint16_t cw) {
	__asm__ __volatile__ ("fldcw %0" :: "m"(cw));
}

void fpu_init(void) {
	size_t cr4;
	__asm__ __volatile__ ("mov %%cr4, %0" : "=r"(cr4));
	cr4 |= 0x200;
	__asm__ __volatile__ ("mov %0, %%cr4" :: "r"(cr4));
	set_fpu_cw(0x37F);
	__asm__ __volatile__ ("fninit");
	__builtin_printf("[fpu] initialized\n");
}

//void fpu_init() {
//	size_t t;
//
//	asm("clts");
//	asm("mov %%cr0, %0" : "=r"(t));
//	t &= ~(1 << 2);
//	t |= (1 << 1);
//	asm("mov %0, %%cr0" :: "r"(t));
//	asm("mov %%cr4, %0" : "=r"(t));
//	t |= 3 << 9;
//	asm("mov %0, %%cr4" :: "r"(t));
//	asm("fninit");
//}
