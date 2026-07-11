#ifndef PIA6502_H
#define PIA6502_H

#include <stdint.h>

#include <kernel/uart.h>

#include <6502/vdg6502.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline uint8_t pia6502_read(uint16_t addr) {
    switch (addr) {
        // Read keyboard data
        case 0: return uart_peek() ? 0 : uart_getchar() | 0x80;
        // Read keyboard status
        case 1: return uart_peek() ? 0 : 0x80;
        // Read display status
        case 2: return uart_poke() ? 0x80 : 0;
    }
    // Other cases should never occur
    return 0;
}

static inline void pia6502_write(uint16_t addr, uint8_t val) {
    //printf("%d %02X\r\n", addr, val);
    if (addr == 2) {
        if (val == 0x7F) return;
        val = val & 0x7F;
        if (val == 0x0D) val = 0x0A; // Replace CR with LF
        uart_putchar(val);
        vdg6502_putch(val);
    }
}

#ifdef __cplusplus
}
#endif

#endif /* PIA6502_H */
