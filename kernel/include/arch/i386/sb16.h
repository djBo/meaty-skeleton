#ifndef KERNEL_SB16_H
#define KERNEL_SB16_H

#include <stdint.h>

#define SB16_IRQ         0x5
#define SB16_DMA_8       0x1
#define SB16_DMA_16      0x5
#define SB16_IO          0x220

#define SB16_CMD_VOLUME  0x22
#define SB16_CMD_TIME    0x40
#define SB16_CMD_RATE    0x41
#define SB16_CMD_OFF_8   0xD0
#define SB16_CMD_ON      0xD1
#define SB16_CMD_OFF     0xD3
#define SB16_CMD_ON_8    0xD4
#define SB16_CMD_OFF_16  0xD5
#define SB16_CMD_ON_16   0xD6
#define SB16_CMD_IRQ     0x80
#define SB16_CMD_VERSION 0xE1

#define SB16_IRQ_2       0x01
#define SB16_IRQ_5       0x02
#define SB16_IRQ_7       0x04
#define SB16_IRQ_10      0x08

#define SB16_OPT_PLAY    0x00
#define SB16_OPT_RECORD  0x08
#define SB16_OPT_AUTO    0x06
#define SB16_OPT_PROG16  0xB0
#define SB16_OPT_PROG8   0xC0
#define SB16_OPT_MONO    0x00
#define SB16_OPT_STEREO  0x20
#define SB16_OPT_UINT    0x00
#define SB16_OPT_INT     0x10

#define SB16_PORT_MIXER  SB16_IO+0x4
#define SB16_PORT_DATA   SB16_IO+0x5
#define SB16_PORT_RESET  SB16_IO+0x6
#define SB16_PORT_READ   SB16_IO+0xA
#define SB16_PORT_WRITE  SB16_IO+0xC
#define SB16_PORT_STATUS SB16_IO+0xE
#define SB16_PORT_ACK    SB16_IO+0xF

#define SB16_FLIPFLOP    0xD8
#define SB16_DMA_BASE    0xC4
#define SB16_DMA_SIZE    0xC6

#define SB16_SAMPLE_RATE 48000
#define SB16_BUFFER_MS   30
#define SB16_BUFFER_SIZE ((size_t) (SB16_SAMPLE_RATE * (SB16_BUFFER_MS / 1000.0)))

void sb16_rate(uint16_t rate);
void sb16_transfer(void *buf, uint32_t len);
void sb16_write(uint8_t b);

void init_sb16();

#endif /* KERNEL_SB16_H */
