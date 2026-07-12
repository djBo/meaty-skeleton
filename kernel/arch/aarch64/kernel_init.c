#include <arch/arm/mmio.h>
#include <kernel/uart.h>

extern void kernel_main(void);

void kernel_init(uint64_t dtb_ptr32, uint64_t x1, uint64_t x2, uint64_t x3) {
    (void) dtb_ptr32;
    (void) x1;
    (void) x2;
    (void) x3;
    mmio_init();
    uart_init();
    kernel_main();
}
