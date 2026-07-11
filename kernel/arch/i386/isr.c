#include <arch/i386/isr.h>
#include <arch/i386/idt.h>
#include <stdio.h>
#include <stdlib.h>

#include "isr.h"

static void *isr_routines[32] = {
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0
};

static char *exception_messages[] = {
	"Division By Zero",
	"Debug",
	"Non Maskable Interrupt",
	"Breakpoint",
	"Into Detected Overflow",
	"Out of Bounds",
	"Invalid Opcode",
	"No Coprocessor",

	"Double Fault",
	"Coprocessor Segment Overrun",
	"Bad TSS",
	"Segment Not Present",
	"Stack Fault",
	"General Protection Fault",
	"Page Fault",
	"Unknown Interrupt",

	"Coprocessor Fault",
	"Alignment Check",
	"Machine Check",
	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved",

	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved"
};

void isr_handler(registers_t *regs) {
	if (regs->int_no < 32) {
		void (*handler)(registers_t *regs);
		handler = isr_routines[regs->int_no];
		if (handler) {
			handler(regs);
		} else {
			printf("%s exception, halting system\n",
					exception_messages[regs->int_no]);
			for (;;) {
				__asm__ __volatile__ ("hlt");
			}
		}
	}
}

void init_isr() {
	idt_set_gate( ISR0, (uint32_t)isr0 , 0x08, 0x8E);
	idt_set_gate( ISR1, (uint32_t)isr1 , 0x08, 0x8E);
	idt_set_gate( ISR2, (uint32_t)isr2 , 0x08, 0x8E);
	idt_set_gate( ISR3, (uint32_t)isr3 , 0x08, 0x8E);
	idt_set_gate( ISR4, (uint32_t)isr4 , 0x08, 0x8E);
	idt_set_gate( ISR5, (uint32_t)isr5 , 0x08, 0x8E);
	idt_set_gate( ISR6, (uint32_t)isr6 , 0x08, 0x8E);
	idt_set_gate( ISR7, (uint32_t)isr7 , 0x08, 0x8E);
	idt_set_gate( ISR8, (uint32_t)isr8 , 0x08, 0x8E);
	idt_set_gate( ISR9, (uint32_t)isr9 , 0x08, 0x8E);
	idt_set_gate(ISR10, (uint32_t)isr10, 0x08, 0x8E);
	idt_set_gate(ISR11, (uint32_t)isr11, 0x08, 0x8E);
	idt_set_gate(ISR12, (uint32_t)isr12, 0x08, 0x8E);
	idt_set_gate(ISR13, (uint32_t)isr13, 0x08, 0x8E);
	idt_set_gate(ISR14, (uint32_t)isr14, 0x08, 0x8E);
	idt_set_gate(ISR15, (uint32_t)isr15, 0x08, 0x8E);
	idt_set_gate(ISR16, (uint32_t)isr16, 0x08, 0x8E);
	idt_set_gate(ISR17, (uint32_t)isr17, 0x08, 0x8E);
	idt_set_gate(ISR18, (uint32_t)isr18, 0x08, 0x8E);
	idt_set_gate(ISR19, (uint32_t)isr19, 0x08, 0x8E);
	idt_set_gate(ISR20, (uint32_t)isr20, 0x08, 0x8E);
	idt_set_gate(ISR21, (uint32_t)isr21, 0x08, 0x8E);
	idt_set_gate(ISR22, (uint32_t)isr22, 0x08, 0x8E);
	idt_set_gate(ISR23, (uint32_t)isr23, 0x08, 0x8E);
	idt_set_gate(ISR24, (uint32_t)isr24, 0x08, 0x8E);
	idt_set_gate(ISR25, (uint32_t)isr25, 0x08, 0x8E);
	idt_set_gate(ISR26, (uint32_t)isr26, 0x08, 0x8E);
	idt_set_gate(ISR27, (uint32_t)isr27, 0x08, 0x8E);
	idt_set_gate(ISR28, (uint32_t)isr28, 0x08, 0x8E);
	idt_set_gate(ISR29, (uint32_t)isr29, 0x08, 0x8E);
	idt_set_gate(ISR30, (uint32_t)isr30, 0x08, 0x8E);
	idt_set_gate(ISR31, (uint32_t)isr31, 0x08, 0x8E);
	//idt_set_gate(SYSCALL, (uint32_t)isr127, 0x08, 0xEE);
	__builtin_printf("[isr] completed\n");
}

void install_service_routine(uint8_t isr, isr_t handler) {
	isr_routines[isr] = handler;
}
