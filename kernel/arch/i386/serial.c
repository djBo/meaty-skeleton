#include <arch/i386/serial.h>
#include <arch/i386/sysio.h>

#include <stdint.h>
#include <stddef.h>

#define PORT 0x3f8          // COM1

uint8_t has_serial;

static int serial_can_read() {
	return inportb(PORT + 5) & 1;
}

static int serial_can_write() {
	return inportb(PORT + 5) & 0x20;
}

char serial_getchar() {
	if (has_serial) {
		while (serial_can_read() == 0);
		return inportb(PORT);
	}
	return -1;
}

void serial_putchar(char c) {
	if (has_serial) {
		while (serial_can_write() == 0);
		outportb(PORT, c);
	}
}

void serial_write(const char *data, size_t size) {
	for (size_t i = 0; i < size; i++)
		serial_putchar(data[i]);
}

void init_serial() {
	outportb(PORT + 1, 0x00);	// Disable all interrupts
	outportb(PORT + 3, 0x80);	// Enable DLAB (set baud rate divisor)
	outportb(PORT + 0, 0x03);	// Set divisor to 3 (lo byte) 38400 baud
	outportb(PORT + 1, 0x00);	//                  (hi byte)
	outportb(PORT + 3, 0x03);	// 8 bits, no parity, one stop bit
	outportb(PORT + 2, 0xC7);	// Enable FIFO, clear them, with 14-byte threshold
	outportb(PORT + 4, 0x0B);	// IRQs enabled, RTS/DSR set
	outportb(PORT + 4, 0x1E);	// Set in loopback mode, test the serial chip
	outportb(PORT + 0, 0xAE);	// Test serial chip (send byte 0xAE and check if serial returns same byte)

	// Check if serial is faulty (i.e: not same byte as sent)
	if (inportb(PORT + 0) != 0xAE) {
		has_serial = 0;
	}

	// If serial is not faulty set it in normal operation mode
	// (not-loopback with IRQs enabled and OUT#1 and OUT#2 bits enabled)
	outportb(PORT + 4, 0x0F);
	has_serial = 1;

}
