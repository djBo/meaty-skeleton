#include <stdio.h>
#include <stdlib.h>

#include <kernel/kernel.h>
#include <arch/i386/multiboot.h>
#include <arch/i386/gdt.h>
#include <arch/i386/idt.h>
#include <arch/i386/isr.h>
#include <arch/i386/irq.h>
#include <arch/i386/keyboard.h>
#include <arch/i386/timer.h>
#include <arch/i386/tty.h>
#include <arch/i386/tss.h>
#include <arch/i386/sb16.h>
#include <arch/i386/serial.h>
#include <arch/i386/sound.h>
#include <kernel/fb.h>
#include <kernel/fpu.h>
#include <arch/i386/mm.h>
#include <arch/i386/paging.h>
#include <arch/i386/sysio.h>

extern void kernel_main(multiboot_info_t *mb_ptr, uint32_t stack_ptr);

void kernel_init(multiboot_info_t *mb_ptr, uint32_t stack_ptr) {
    init_term(mb_ptr);
    init_serial();
    printf("Kernel initializing...\n");
    init_gdt();
    init_idt();
    init_tss(5, 0x10, 0);
    init_isr();
    init_irq();
    init_timer();
    init_keyboard();
    init_mm(mb_ptr);
    init_paging(mb_ptr);
    //init_fpu();
    init_sound();
    init_sb16();

    tss_set_stack(0x10, stack_ptr);

    kernel_main(mb_ptr, stack_ptr);
}
