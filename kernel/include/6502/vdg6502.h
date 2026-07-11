#ifndef VDG6502_H
#define VDG6502_H

#include <stdint.h>

#define VDG_WIDTH 256
#define VDG_HEIGHT 192
#define VDG_PPP 2
#define VDG_SIZE VDG_WIDTH * VDG_HEIGHT / 8

#ifdef __cplusplus
extern "C" {
#endif

void vdg6502_init(void);

uint8_t vdg6502_read(uint16_t addr);
void vdg6502_write(uint16_t addr, uint8_t val);

void vdg6502_putch(uint8_t c);
void vdg6502_draw(void);

#ifdef __cplusplus
}
#endif

#endif /* VDG6502_H */
