#ifndef KERNEL_MMIO_H
#define KERNEL_MMIO_H

#include <stdint.h>
#include <stddef.h>

//static const uint32_t MMIO_BASE = 0x20000000;
extern uint32_t MMIO_BASE;

void mmio_init(void);

// Memory-Mapped I/O output
static inline __attribute__((always_inline)) void mmio_write(uint32_t reg, uint32_t data) {
    *(volatile uint32_t*)(MMIO_BASE + reg) = data;
}

// Memory-Mapped I/O input
static inline __attribute__((always_inline)) uint32_t mmio_read(uint32_t reg) {
    return *(volatile uint32_t*)(MMIO_BASE + reg);
}

#endif /* KERNEL_MMIO_H */
