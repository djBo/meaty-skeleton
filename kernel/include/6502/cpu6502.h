#ifndef CPU6502_H
#define CPU6502_H

//#define CPU6502_DEBUG
//#define CPU6502_USE_SWITCH

//#define CPU6502_RAM_INTERNAL
//#define CPU6502_RAM_EXTERNAL

//#define CPU6502_FAST_DEVPOINTERS /* 5.086*/
//#define CPU6502_SLOW_DEVPOINTERS /*5.021*/
//#define CPU6502_FAST_DEVLOOKUP /* 3.996 */
// Without: 3.125

#ifdef CPU6502_USE_SWITCH
// Always combine static inline for the operation methods when using a switch block for opcode selection
#define CPU6502_STATIC_INLINE
#else
// The extra annotation make no measurable difference when using the instruction table for opcode selection
#undef CPU6502_STATIC_INLINE
#endif
#if !defined(CPU6502_RAM_INTERNAL) && !defined(CPU6502_RAM_EXTERNAL)
#define CPU6502_RAM_INTERNAL
#endif

#ifdef CPU6502_DEBUG
#include <stdio.h>
#endif
#include <stdint.h>
#include <stdbool.h>
#ifdef CPU6502_RAM_INTERNAL
#include <string.h>
#include <arch/arm/mm.h>
#endif

#if defined(CPU6502_FAST_DEVPOINTERS) || defined(CPU6502_SLOW_DEVPOINTERS)
#define CPU6502_MAX_DEVICES 16
#endif

typedef uint8_t (*ReadFunc)(uint16_t addr);
typedef void (*WriteFunc)(uint16_t addr, uint8_t val);

typedef struct {
	uint16_t start;
	uint16_t end;
	ReadFunc read_io;
	WriteFunc write_io;
} DEV6502;

typedef struct {
    uint8_t a;
    uint8_t x;
    uint8_t y;
    uint8_t sp;
    uint16_t pc;
    uint8_t pf;
#ifdef CPU6502_RAM_INTERNAL
    uint8_t *ram;
#else
    ReadFunc read_mem;
    WriteFunc write_mem;
#endif
#if defined(CPU6502_FAST_DEVPOINTERS) || defined(CPU6502_SLOW_DEVPOINTERS)
    DEV6502 devices[CPU6502_MAX_DEVICES];
    uint32_t deviceCount;
#endif
    bool halted;
#ifdef CPU6502_DEBUG
    bool debug;
#endif
} CPU6502;

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CPU6502_RAM_EXTERNAL
void cpu6502_init(CPU6502 *cpu, ReadFunc read, WriteFunc write);
#else
void cpu6502_init(CPU6502 *cpu);
void cpu6502_load(CPU6502 *cpu, void *data, uint16_t start, int32_t len);
#endif
void cpu6502_reset(CPU6502 *cpu);
void cpu6502_step(CPU6502 *cpu);

bool cpu6502_device(CPU6502 *cpu, uint16_t start, uint16_t end, ReadFunc read, WriteFunc write);

#ifdef __cplusplus
}
#endif

#endif /* CPU6502_H */
