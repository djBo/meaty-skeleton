#include <arch/i386/idt.h>
#include <arch/i386/irq.h>
#include <arch/i386/sysio.h>

#include "irq.h"
#include "isr.h"

static void *irq_routines[16] = {
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0
};

static void irq_remap(void) {
	outportb(0x20, 0x11);
	outportb(0xA0, 0x11);
	outportb(0x21, 0x20);
	outportb(0xA1, 0x28);
	outportb(0x21, 0x04);
	outportb(0xA1, 0x02);
	outportb(0x21, 0x01);
	outportb(0xA1, 0x01);
	outportb(0x21, 0x0);
	outportb(0xA1, 0x0);
}

void init_irq() {
	irq_remap();

	idt_set_gate( IRQ0, (unsigned) irq0 , 0x08, 0x8E);
	idt_set_gate( IRQ1, (unsigned) irq1 , 0x08, 0x8E);
	idt_set_gate( IRQ2, (unsigned) irq2 , 0x08, 0x8E);
	idt_set_gate( IRQ3, (unsigned) irq3 , 0x08, 0x8E);
	idt_set_gate( IRQ4, (unsigned) irq4 , 0x08, 0x8E);
	idt_set_gate( IRQ5, (unsigned) irq5 , 0x08, 0x8E);
	idt_set_gate( IRQ6, (unsigned) irq6 , 0x08, 0x8E);
	idt_set_gate( IRQ7, (unsigned) irq7 , 0x08, 0x8E);

	idt_set_gate( IRQ8, (unsigned) irq8 , 0x08, 0x8E);
	idt_set_gate( IRQ9, (unsigned) irq9 , 0x08, 0x8E);
	idt_set_gate(IRQ10, (unsigned) irq10, 0x08, 0x8E);
	idt_set_gate(IRQ11, (unsigned) irq11, 0x08, 0x8E);
	idt_set_gate(IRQ12, (unsigned) irq12, 0x08, 0x8E);
	idt_set_gate(IRQ13, (unsigned) irq13, 0x08, 0x8E);
	idt_set_gate(IRQ14, (unsigned) irq14, 0x08, 0x8E);
	idt_set_gate(IRQ15, (unsigned) irq15, 0x08, 0x8E);
	__builtin_printf("[irq] completed\n");
}

void install_interrupt_handler(uint8_t irq, isr_t handler) {
	irq_routines[irq] = handler;
}

void irq_handler(registers_t *regs) {
	/* This is a blank function pointer */
	void (*handler)(registers_t *regs);

	/* Find out if we have a custom handler to run for this
	 *  IRQ, and then finally, run it */
	handler = irq_routines[regs->int_no - 32];
	if (handler) {
		handler(regs);
	}

	/* If the IDT entry that was invoked was greater than 40
	 *  (meaning IRQ8 - 15), then we need to send an EOI to
	 *  the slave controller */
	if (regs->int_no >= 40) {
		outportb(0xA0, 0x20);
	}

	/* In either case, we need to send an EOI to the master
	 *  interrupt controller too */
	outportb(0x20, 0x20);
}
