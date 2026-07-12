#include <arch/arm/mmio.h>

uint32_t MMIO_BASE;

void mmio_init(void) {
    if (MMIO_BASE) return;
    uint32_t reg;
#if __aarch64__
    asm volatile ("mrs %x0, midr_el1" : "=r" (reg));
#else
    asm volatile ("mrc p15,0,%0,c0,c0,0" : "=r" (reg));
#endif
    switch ((reg >> 4) & 0xFFF) {
        case 0xB76: MMIO_BASE = 0x20000000; break;
        case 0xC07: MMIO_BASE = 0x3F000000; break;
        case 0xD03: MMIO_BASE = 0x3F000000; break;
        case 0xD08: MMIO_BASE = 0xFE000000; break;
        default:    MMIO_BASE = 0x20000000; break;
    }
}
