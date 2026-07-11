#include <arch/i386/sb16.h>

#include <arch/i386/irq.h>
#include <arch/i386/sound.h>
#include <arch/i386/sysio.h>
#include <arch/i386/timer.h>

#include <stdio.h>
#include <stdint.h>

static int16_t buffer[SB16_BUFFER_SIZE];

static void sb16_configure() {
	outportb(SB16_PORT_MIXER, SB16_CMD_IRQ);
	outportb(SB16_PORT_DATA, SB16_IRQ_5);

	sb16_transfer(buffer, SB16_BUFFER_SIZE);
	sb16_rate(SB16_SAMPLE_RATE);

	uint16_t sample_count = (SB16_BUFFER_SIZE / 2) - 1;
	sb16_write(SB16_OPT_PLAY | SB16_OPT_PROG16 | SB16_OPT_AUTO);
	sb16_write(SB16_OPT_INT | SB16_OPT_MONO);
	sb16_write((uint8_t) ((sample_count >> 0) & 0xFF));
	sb16_write((uint8_t) ((sample_count >> 8) & 0xFF));

	sb16_write(SB16_CMD_ON);
	sb16_write(SB16_CMD_ON_16);
}

static void sb16_reset() {
	__builtin_printf("[snd] ");
	outportb(SB16_PORT_RESET, 1);
	timer_wait(3);
	outportb(SB16_PORT_RESET, 0);

	uint8_t status = inportb(SB16_PORT_STATUS);
	if (status ^ 0x80) {
		__builtin_printf("no hardware: 0x%X", status);
		goto fail;
	}

	status = inportb(SB16_PORT_READ);
	if (status != 0xAA) {
		__builtin_printf("no status: 0x%X", status);
		goto fail;
	}

	outportb(SB16_PORT_WRITE, SB16_CMD_VERSION);
	uint8_t major = inportb(SB16_PORT_READ);
	uint8_t minor = inportb(SB16_PORT_READ);
	if (major < 4) {
		status = (major << 4) | minor;
		__builtin_printf("wrong version: 0x%X", status);
		goto fail;
	}
	printf("initialized");

fail:
	__builtin_printf("\n");
}

void sb16_rate(uint16_t rate) {
	sb16_write(SB16_CMD_RATE);
	sb16_write((uint8_t) ((rate >> 8) & 0xFF));
	sb16_write((uint8_t) (rate & 0xFF));
}

void sb16_irq_handler(registers_t *regs) {
	//__builtin_printf("a");

	sound_fill(&buffer[0], (SB16_BUFFER_SIZE / 2));

	inportb(SB16_PORT_STATUS); //
	inportb(SB16_PORT_ACK);
}

void sb16_read(uint8_t b) {
	while (inportb(SB16_PORT_READ) & 0x80);
	outportb(SB16_PORT_READ, b);
}

void sb16_transfer(void *buf, uint32_t len) {
	uint8_t mode = 0x48;

	// Disable DMA channel
	outportb(SB16_CMD_ON_8, 4 + (SB16_DMA_16 % 4));

	// Clear byte-pointer flip-flop
	outportb(SB16_FLIPFLOP, 1);

	// Write DMA mode for transfer
	outportb(SB16_CMD_ON_16, (SB16_DMA_16 % 4) | mode | (1 << 4));

	// write buffer offset (div 2 for 16-bit)
	uint16_t offset = (((uintptr_t) buf) / 2) % 65536;
	outportb(SB16_DMA_BASE, (uint8_t) ((offset >> 0) & 0xFF));
	outportb(SB16_DMA_BASE, (uint8_t) ((offset >> 8) & 0xFF));

	// write transfer length
	outportb(SB16_DMA_SIZE, (uint8_t) (((len - 1) >> 0) & 0xFF));
	outportb(SB16_DMA_SIZE, (uint8_t) (((len - 1) >> 8) & 0xFF));

	// write buffer
	outportb(0x8B, ((uintptr_t) buf) >> 16);

	// enable DMA channel
	outportb(SB16_CMD_ON_8, SB16_DMA_16 % 4);
}

void sb16_write(uint8_t b) {
	while (inportb(SB16_PORT_WRITE) & 0x80);
	outportb(SB16_PORT_WRITE, b);
}

void init_sb16() {
	sb16_reset();
	install_interrupt_handler(SB16_IRQ, sb16_irq_handler);
	sb16_configure();
}
