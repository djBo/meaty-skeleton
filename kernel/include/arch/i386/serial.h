#ifndef KERNEL_SERIAL_H
#define KERNEL_SERIAL_H

#include <stdint.h>
#include <stddef.h>

extern uint8_t has_serial;

char serial_getchar();
void serial_putchar(char c);
void serial_write(const char* data, size_t size);

void init_serial();

#endif /* KERNEL_SERIAL_H */
