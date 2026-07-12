#include <stdio.h>
#include <stdint.h>

#include <kernel/fb.h>
#include <kernel/fpu.h>
#include <kernel/uart.h>

#include <arch/arm/atag.h>
#include <arch/arm/initrd.h>
#include <arch/arm/mm.h>
#include <arch/arm/mmio.h>
#include <arch/arm/mmu.h>

extern void kernel_main(void);

void kernel_init(uint32_t r0, uint32_t r1, uint32_t atags) {
    (void) r0;
    (void) r1;

    if (atags == 0x00)
        atags = 0x100;
    mmio_init();
    atag_init((atag_t *)atags);
    srand(rand());
    fpu_init();
    uart_init();
    printf("Kernel initializing...%08X\r\n", MMIO_BASE);
    mem_init((atag_t *)atags);
    initrd_init((atag_t *)atags);
    fb_init(NULL);
    mmu_init();
    kernel_main();
}
