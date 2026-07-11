#include <stddef.h>
#include <stdint.h>

#include <kernel/kernel.h>
#include <kernel/uart.h>
//#include <kernel/mm.h>
#include <arch/arm/mmio.h>
//
//
//
#include <kernel/fb.h>
#include <arch/arm/timer.h>
#include <arch/arm/watchdog.h>

//#include <kernel/debug.h>

#include <6502/cpu6502.h>
#include <6502/vdg6502.h>

//#include <6502/tst6502.h>
//#include <6502/basic.h>
//#include <6502/wozmon.h>
#include <6502/krusader6502.h>

#include <stdlib.h>
#include <stdio.h>

#ifdef CPU6502_RAM_EXTERNAL
//uint8_t ram[65536] __attribute__((aligned(1)));
uint8_t *ram = __6502_functional_test_bin;

static inline __attribute__((always_inline)) uint8_t read_mem(uint16_t addr) {
    if (addr >= 0xC000 && addr < 0xD800) {
        return vdg6502_read(addr ^ 0xC000);
    }
    return ram[addr];
}

static inline __attribute__((always_inline)) void write_mem(uint16_t addr, uint8_t val) {
    if (addr >= 0xC000 && addr < 0xD800) {
        //printf("Wrote to VRAM at %04X\r\n", addr ^ 0xC000);
        vdg6502_write(addr ^ 0xC000, val);
    } else ram[addr] = val;
}
#endif

#if defined(__cplusplus)
extern "C" /* Use C linkage for kernel_main. */
#endif
void kernel_main(void) {
    //usleep(2000000);

//W 42
//\12345678901234567890123456789012345678901

    //fb_flip();
    fb_rainbow();
    //fb_flip();
    //fb_con(true);
    //printf("Hello, kernel World!\r\n");
    //fb_con(false);
    //usleep(2000000);
    //printf("r0: 0x%08X, r1: 0x%08X, atags: 0x%08X\r\n", (unsigned int) r0, (unsigned int) r1, (unsigned int) atags);
    //extern uint32_t __end;
    //printf("End of kernel: %08X\r\n", &__end);
    //uint32_t * addr = 0x0001E000;
    //debug_mem(addr, 256);


    //debug_tags((atag_t *)atags);
    printf("\r\n");
    uint32_t start = mmio_read(SYSTMR_LO);

    //extern initrd_t initrd;
    //if (initrd.addr) {
    //    //ram = (unsigned char *)initrd.addr;
    //}

    CPU6502 cpu;
#ifdef CPU6502_RAM_INTERNAL
    cpu6502_init(&cpu);
    //cpu.ram = __6502_functional_test_bin;
#else
    cpu6502_init(&cpu, read_mem, write_mem);
#endif
    //cpu6502_load(&cpu, &basic, 0xE000, 4096);
    //cpu6502_load(&cpu, &wozmon, 0xFF00, 256);
    cpu6502_load(&cpu, &krusader6502, 0xE000, 8192);
    cpu6502_reset(&cpu);
    //cpu6502_load(&cpu, &__6502_functional_test_bin, 0, 65536);
    //cpu.pc = 0x400;
    vdg6502_init();
    //cpu6502_device(&cpu, 0xC000, 0xC000 + VDG_SIZE - 1, vdg6502_read, vdg6502_write);
    //cpu6502_device(&cpu, 0xD010, 0xD013, vdg6502_read, vdg6502_write);
    //cpu.pc = 0x0400;

    int i = 0;
    uint16_t last = cpu.pc;
    while (!cpu.halted) {
        cpu6502_step(&cpu);
        vdg6502_draw();
        i++;
        if (cpu.pc == last) {
            if (cpu.pc == 0x3469) {
                printf("We hit our target!\r\n");
                cpu.halted = true;
            } else {
                printf("Stuck at %04X after %d instructions\r\n", cpu.pc, i);
                break;
            }
        }
        last = cpu.pc;
        //if (i > 100) break;
    }

    uint32_t end = mmio_read(SYSTMR_LO);
    printf("\r\n\r\nTotal instructions: %d\r\n", i);
    double seconds = (double)(end - start) / 1000000;
    int whole = (int)seconds;
    int frac = (int)((seconds - whole) * 1000.0);
    printf("Elapsed: %d.%03d seconds\r\n", whole, frac);

    double mips = (i / seconds) / 1000000.0;
    whole = (int)mips;
    frac = (int)((mips - whole) * 1000.0);
    printf("%d.%03d MIPS\r\n", whole, frac);

    double freq = mips * (1.0 / 0.43);
    whole = (int)freq;
    frac = (int)((freq - whole) * 1000.0);
    printf("%d.%03d MHz\r\n", whole, frac);

    usleep(2000000);
    fb_flip();
    usleep(2000000);
    fb_flip();

    printf("Listening...\r\n");

    char c;
    while (1) {
        if (uart_peek()) {
            vdg6502_draw();
            continue;
        }
        c = getchar();
        putchar(c);
        if (c == '\r') {
            putchar('\n');
        }
        if (c == 'q') {
            fb_clear();
            reboot();
        }
    }

}
