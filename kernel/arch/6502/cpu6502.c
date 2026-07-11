#include <6502/cpu6502.h>
#include <6502/pia6502.h>
#include <6502/vdg6502.h>

typedef enum AddressingMode {
	IMPLIED,     // E.g. none
	ACCUMULATOR, // A
	IMMEDIATE,   // #$hh or #nn
	RELATIVE,    // $hh or $n
	ZEROPAGE,    // $hh or n
	ZEROPAGEX,   // $hh,X or n,X
	ZEROPAGEY,   // $hh,Y or n,Y
	ABSOLUTE,    // $hhhh or nn
	ABSOLUTEX,   // $hhhh,X or nn,X
	ABSOLUTEY,   // $hhhh,Y or nn,Y
	INDIRECT,    // ($hhhh) or (nn)
	INDIRECTX,   // ($hh,X) or (n,X) a.k.a. Indexed Indirect
	INDIRECTY,   // ($hh),Y or (n),Y a.k.a. Indirect Indexed
} AddressingMode;

const char *modes[] = {
	[IMPLIED] = "Implied",     // E.g. none
	[ACCUMULATOR] = "Accumulator", // A
	[IMMEDIATE] = "Immediate",   // #$hh or #nn
	[RELATIVE] = "Relative",    // $hh or $n
	[ZEROPAGE] = "Zero Page",    // $hh or n
	[ZEROPAGEX] = "Zero Page, X",   // $hh,X or n,X
	[ZEROPAGEY] = "Zero Page, Y",   // $hh,Y or n,Y
	[ABSOLUTE] = "Absolute",    // $hhhh or nn
	[ABSOLUTEX] = "Absolute, X",   // $hhhh,X or nn,X
	[ABSOLUTEY] = "Absolute, Y",   // $hhhh,Y or nn,Y
	[INDIRECT] = "Indirect",    // ($hhhh) or (nn)
	[INDIRECTX] = "Indirect, X",   // ($hh,X) or (n,X) a.k.a. Indexed Indirect
	[INDIRECTY] = "Indirect, Y",    // ($hh),Y or (n),Y a.k.a. Indirect Indexed
};

const char *ops[] = {
	[IMPLIED] = "(%s)\n",     // E.g. none
	[ACCUMULATOR] = "A (%s)\n", // A
	[IMMEDIATE] = "#%02X (%s)\n",   // #$hh or #nn
	[RELATIVE] = "$%02X (%s)\n",    // $hh or $n
	[ZEROPAGE] = "$%02X (%s)\n",    // $hh or n
	[ZEROPAGEX] = "$%02X,X (%s)\n",   // $hh,X or n,X
	[ZEROPAGEY] = "$%02X,Y (%s)\n",   // $hh,Y or n,Y
	[ABSOLUTE] = "$%02X%02X (%s)\n",    // $hhhh or nn
	[ABSOLUTEX] = "$%02X%02X,X (%s)\n",   // $hhhh,X or nn,X
	[ABSOLUTEY] = "$%02X%02X,Y (%s)\n",   // $hhhh,Y or nn,Y
	[INDIRECT] = "($%02X%02X) (%s)\n",    // ($hhhh) or (nn)
	[INDIRECTX] = "($%02X,X) (%s)\n",   // ($hh,X) or (n,X) a.k.a. Indexed Indirect
	[INDIRECTY] = "($%02X),Y (%s)\n",    // ($hh),Y or (n),Y a.k.a. Indirect Indexed
};

#ifndef CPU6502_USE_SWITCH
typedef void (*InstructionFunc)(CPU6502 *, AddressingMode);

typedef struct {
	InstructionFunc execute;
	AddressingMode mode;
	const char *name;
} Instruction;
#endif

const uint16_t NMI = 0xFFFA;
const uint16_t RES = 0xFFFC;
const uint16_t IRQ = 0xFFFE;

//------------------------------------------------------------------------------

const uint8_t F_CARRY = 0x01;
const uint8_t F_ZERO = 0x02;
const uint8_t F_INTERRUPT = 0x04;
const uint8_t F_DECIMAL = 0x08;
const uint8_t F_BREAK = 0x10;
const uint8_t F_UNUSED = 0x20;
const uint8_t F_OVERFLOW = 0x40;
const uint8_t F_NEGATIVE = 0x80;

static inline void set_flag(CPU6502 *cpu, uint8_t flag, bool val) {
	if (val) cpu->pf |= flag;
	else cpu->pf &= (~flag);
}

static inline bool has_flag(CPU6502 *cpu, uint8_t flag) {
	return (cpu->pf & flag) == flag;
}

#define zerocalc(cpu, n) set_flag(cpu, F_ZERO, !((n) & 0x00FF))
#define signcalc(cpu, n) set_flag(cpu, F_NEGATIVE, (n) & 0x0080)
#define carrycalc(cpu, n) set_flag(cpu, F_CARRY, (n) & 0xFF00)
#define overflowcalc(cpu, n, m, o) set_flag(cpu, F_OVERFLOW,  ((n) ^ (uint16_t)(m)) & ((n) ^ (o)) & 0x0080);

//------------------------------------------------------------------------------

#ifdef CPU6502_RAM_INTERNAL
inline static __attribute__((always_inline)) uint8_t read_mem(CPU6502 *cpu, uint16_t addr) {
    return cpu->ram[addr];
}

inline static __attribute__((always_inline)) void write_mem(CPU6502 *cpu, uint16_t addr, uint8_t val) {
    cpu->ram[addr] = val;
}
#endif

static inline uint8_t readMem(CPU6502 *cpu, uint16_t addr) {
#ifdef CPU6502_FAST_DEVPOINTERS
    DEV6502 *dev = cpu->devices;
    DEV6502 *end = dev + cpu->deviceCount;
    while (dev != end) {
        if (addr < dev->start)
            break;
        //if (addr >= dev->start && addr <= dev->end)
        if (addr <= dev->end)
            return dev->read_io(addr ^ dev->start);
        ++dev;
    }
#elifdef CPU6502_SLOW_DEVPOINTERS
    for (uint32_t i = 0; i < cpu->deviceCount; i++) {
        DEV6502 *dev = &cpu->devices[i];
        if (addr >= dev->start && addr <= dev->end)
            return dev->read_io(addr ^ dev->start);
    }
#elifdef CPU6502_FAST_DEVLOOKUP
    if ((uint16_t)(addr - 0xC000) < 0x1800) {
        return vdg6502_read(addr ^ 0xC000);
    }
#else
    //if (addr >= 0xC000 && addr < 0xD800) { // Just as fast as the FAST versions
    //    return vdg6502_read(addr);
    //}
    //printf("Here then?");
    if (addr >= 0xD010 && addr < 0xD014) {
        return pia6502_read(addr ^ 0xD010);
    }
#endif
#ifdef CPU6502_RAM_INTERNAL
    return read_mem(cpu, addr);
#else
    return cpu->read_mem(addr);
#endif
}

static inline void writeMem(CPU6502 *cpu, uint16_t addr, uint8_t val) {
#ifdef CPU6502_FAST_DEVPOINTERS
    DEV6502 *dev = cpu->devices;
    DEV6502 *end = dev + cpu->deviceCount;
    while (dev != end) {
        if (addr < dev->start)
            break;
        //if (addr >= dev->start && addr <= dev->end)
        if (addr <= dev->end) {
            dev->write_io(addr ^ dev->start, val);
            return;
        }
        ++dev;
    }
#elifdef CPU6502_SLOW_DEVPOINTERS
    for (uint32_t i = 0; i < cpu->deviceCount; i++) {
        DEV6502 *dev = &cpu->devices[i];
        if (addr >= dev->start && addr <= dev->end) {
            dev->write_io(addr ^ dev->start, val);
            return;
        }
    }
#elifdef CPU6502_FAST_DEVLOOKUP
    if ((uint16_t)(addr - 0xC000) < 0x1800) {
        vdg6502_write(addr, val);
        return;
    }
#else
    //if (addr >= 0xC000 && addr < 0xD800) {
    //    vdg6502_write(addr, val);
    //    return;
    //}
    if (addr >= 0xD010 && addr < 0xD014) {
        pia6502_write(addr ^ 0xD010, val);
        return;
    }
    if (addr == 0xDFFF && val) {
        cpu->halted = true;
    }
#endif
#ifdef CPU6502_RAM_INTERNAL
    write_mem(cpu, addr, val);
#else
    cpu->write_mem(addr, val);
#endif
}

/*
 * readNext() returns the byte value at the current processor counter.
 */
static inline uint8_t readNext(CPU6502 *cpu) {
	return readMem(cpu, cpu->pc++);
}

/*
 * readWord(addr) returns the word value at the given address in Little-Endian.
 */
static inline uint16_t readWord(CPU6502 *cpu, uint16_t addr) {
	uint8_t lo = readMem(cpu, addr++);
	uint8_t hi = readMem(cpu, addr);
	return hi << 8 | lo;
}

/*
 * Pop a single byte from the stack, pre-incrementing the stack pointer.
 */
static inline uint8_t popByte(CPU6502 *cpu) {
	return readMem(cpu, ++cpu->sp | 0x0100);
}

/* 
 * Pop a word from the stack in Little-Endian.
 */
static inline uint16_t popWord(CPU6502 *cpu) {
	uint8_t lo = popByte(cpu);
	uint8_t hi = popByte(cpu);
	return hi << 8 | lo;
}

/* 
 * Push a single byte on the stack, post-decrementing the stack pointer.
 */
static inline void pushByte(CPU6502 *cpu, uint8_t val) {
	writeMem(cpu, cpu->sp-- | 0x0100, val);
}

/* 
 * Push a word on the stack in Little-Endian.
 */
static inline void pushWord(CPU6502 *cpu, uint16_t val) {
	pushByte(cpu, val >> 8);
	pushByte(cpu, val);
}

//------------------------------------------------------------------------------

static inline uint16_t fetchOperand(CPU6502 *cpu, AddressingMode mode) {
	if (mode == ACCUMULATOR) {
#ifdef CPU6502_DEBUG
		if (cpu->debug) printf("A\n");
#endif
		return cpu->a;
	}

	uint8_t lo, hi;
	lo = readNext(cpu);

	switch (mode) {
		case ABSOLUTE:
		case ABSOLUTEX:
		case ABSOLUTEY:
		case INDIRECT: {
			hi = readNext(cpu);
#ifdef CPU6502_DEBUG
			if (cpu->debug) printf(ops[mode], hi, lo, modes[mode]);
#endif
			return lo + (hi << 8);
		}
		default: {
#ifdef CPU6502_DEBUG
			if (cpu->debug) printf(ops[mode], lo, modes[mode]);
#endif
			return lo;
		}
	}
}

static inline uint16_t effectiveAddress(CPU6502 *cpu, AddressingMode mode) {
	uint16_t op = fetchOperand(cpu, mode);
	switch (mode) {
		case ZEROPAGE: return (uint8_t)op;
		case ZEROPAGEX: return (uint8_t)(op + cpu->x);
		case ZEROPAGEY: return (uint8_t)(op + cpu->y);
		case ABSOLUTE: return op;
		case ABSOLUTEX: return op + cpu->x;
		case ABSOLUTEY: return op + cpu->y;
		case ACCUMULATOR:
		case IMMEDIATE:
		case RELATIVE: return op; // Technically speaking incorrect!
		case INDIRECT: return readWord(cpu, op);
		case INDIRECTX: return readWord(cpu, (uint8_t)(op + cpu->x));
		case INDIRECTY: return readWord(cpu, (uint8_t)op) + cpu->y;
		default: return 0; // This is actually bad. In Java I can throw an exception. No clue what to do here :(
	}
}

static inline uint8_t readOperand(CPU6502 *cpu, AddressingMode mode) {
	uint16_t addr = effectiveAddress(cpu, mode);
	switch (mode) {
		case IMMEDIATE:
		case RELATIVE: return addr;
		default: {
			return readMem(cpu, addr);
		}
	}
}

//------------------------------------------------------------------------------

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void adc(CPU6502 *cpu, AddressingMode mode) { // Add with carry, NVZC
	uint8_t operand = readOperand(cpu, mode);
	uint16_t result = (uint16_t)cpu->a + operand + (uint16_t)(cpu->pf & F_CARRY);
	if (has_flag(cpu, F_DECIMAL)) {
		if (((cpu->a & 0x0F) + (operand & 0x0F) + (cpu->pf & F_CARRY)) > 9) {
			result += 0x06;
		}
		if (result > 0x99) {
			result += 0x60;
			set_flag(cpu, F_CARRY, true);
		} else {
			set_flag(cpu, F_CARRY, false);
		}
	} else {
		carrycalc(cpu, result);
	}
	zerocalc(cpu, result);
	overflowcalc(cpu, result, cpu->a, operand);
	signcalc(cpu, result);

	cpu->a = result;
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void and(CPU6502 *cpu, AddressingMode mode) { // Bitwise AND with accumulator, NZ
	uint8_t operand = readOperand(cpu, mode);
	uint16_t result = (uint16_t)cpu->a & operand;
	zerocalc(cpu, result);
	signcalc(cpu, result);
	cpu->a = result;
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void asl(CPU6502 *cpu, AddressingMode mode) { // Arithmetic shift left, NZC
	uint16_t addr = effectiveAddress(cpu, mode);
	uint8_t operand = (mode == ACCUMULATOR) ? cpu->a : readMem(cpu, addr);
	uint16_t result = operand << 1;
	carrycalc(cpu, result);
	zerocalc(cpu, result);
	signcalc(cpu, result);
	if (mode == ACCUMULATOR) cpu->a = result;
	else writeMem(cpu, addr, result);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void bcc(CPU6502 *cpu, AddressingMode mode) { // Branch on carry clear
	uint8_t operand = readOperand(cpu, mode);
	if (!has_flag(cpu, F_CARRY)) {
		cpu->pc += (int8_t) operand;
	}
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void bcs(CPU6502 *cpu, AddressingMode mode) { // Branch on carry set
	uint8_t operand = readOperand(cpu, mode);
	if (has_flag(cpu, F_CARRY)) {
		cpu->pc += (int8_t) operand;
	}
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void beq(CPU6502 *cpu, AddressingMode mode) { // Branch on equals
	uint8_t operand = readOperand(cpu, mode);
	if (has_flag(cpu, F_ZERO)) {
		cpu->pc += (int8_t) operand;
	}
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void bit(CPU6502 *cpu, AddressingMode mode) { // Test bits, NVZ
	uint8_t operand = readOperand(cpu, mode);
	uint16_t result = (uint16_t)cpu->a & (uint16_t)operand;
	zerocalc(cpu, result);
	cpu->pf = (cpu->pf & 0x3F) | (uint8_t)(operand & 0xC0);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void bmi(CPU6502 *cpu, AddressingMode mode) { // Branch on minus
	uint8_t operand = readOperand(cpu, mode);
	if (has_flag(cpu, F_NEGATIVE)) {
		cpu->pc += (int8_t) operand;
	}
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void bne(CPU6502 *cpu, AddressingMode mode) { // Branch on not equal
	uint8_t operand = readOperand(cpu, mode);
	if (!has_flag(cpu, F_ZERO)) {
		cpu->pc += (int8_t) operand;
	}
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void bpl(CPU6502 *cpu, AddressingMode mode) { // Branch on plus
	uint8_t operand = readOperand(cpu, mode);
	if (!has_flag(cpu, F_NEGATIVE)) {
		cpu->pc += (int8_t) operand;
	}
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void brk(CPU6502 *cpu, AddressingMode mode) { // Break, B
	(void) mode;
	pushWord(cpu, cpu->pc + 1); // +1 since reading the instruction has only consumed one cycle
	pushByte(cpu, cpu->pf | F_BREAK);
	set_flag(cpu, F_INTERRUPT, true);
	cpu->pc = readWord(cpu, IRQ);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void bvc(CPU6502 *cpu, AddressingMode mode) { // Branch on overflow clear
	uint8_t operand = readOperand(cpu, mode);
	if (!has_flag(cpu, F_OVERFLOW)) {
		cpu->pc += (int8_t) operand;
	}
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void bvs(CPU6502 *cpu, AddressingMode mode) { // Branch on overflow set
	uint8_t operand = readOperand(cpu, mode);
	if (has_flag(cpu, F_OVERFLOW)) {
		cpu->pc += (int8_t) operand;
	}
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void clc(CPU6502 *cpu, AddressingMode mode) { // Clear carry, C
	(void) mode;
	set_flag(cpu, F_CARRY, false);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void cld(CPU6502 *cpu, AddressingMode mode) { // Clear decimal, D
	(void) mode;
	set_flag(cpu, F_DECIMAL, false);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void cli(CPU6502 *cpu, AddressingMode mode) { // Clear interrupt, I
	(void) mode;
	set_flag(cpu, F_INTERRUPT, false);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void clv(CPU6502 *cpu, AddressingMode mode) { // Clear overflow, O
	(void) mode;
	set_flag(cpu, F_OVERFLOW, false);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void cmp(CPU6502 *cpu, AddressingMode mode) { // Compare accumulator, NZC
	uint8_t operand = readOperand(cpu, mode);
	uint16_t result = (uint16_t)cpu->a - operand;
	set_flag(cpu, F_CARRY, cpu->a >= operand);
	set_flag(cpu, F_ZERO, cpu->a == operand);
	signcalc(cpu, result);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void cpx(CPU6502 *cpu, AddressingMode mode) { // Compare x register, NZC
	uint8_t operand = readOperand(cpu, mode);
	uint16_t result = (uint16_t)cpu->x - operand;
	set_flag(cpu, F_CARRY, cpu->x >= operand);
	set_flag(cpu, F_ZERO, cpu->x == operand);
	signcalc(cpu, result);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void cpy(CPU6502 *cpu, AddressingMode mode) { // Compare y register, NZC
	uint8_t operand = readOperand(cpu, mode);
	uint16_t result = (uint16_t)cpu->y - operand;
	set_flag(cpu, F_CARRY, cpu->y >= operand);
	set_flag(cpu, F_ZERO, cpu->y == operand);
	signcalc(cpu, result);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void dec(CPU6502 *cpu, AddressingMode mode) { // Decrement memory, NZ
	if (mode == ACCUMULATOR) {
		cpu->a--;
		zerocalc(cpu, cpu->a);
		signcalc(cpu, cpu->a);
	} else {
		uint16_t eaddr = effectiveAddress(cpu, mode);
		uint8_t operand = readMem(cpu, eaddr);
		uint16_t result = (uint16_t)operand - 1;
		zerocalc(cpu, result);
		signcalc(cpu, result);
		writeMem(cpu, eaddr, result);
	}
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void dex(CPU6502 *cpu, AddressingMode mode) { // Decrement x register, NZ
	(void) mode;
	cpu->x--;
	zerocalc(cpu, cpu->x);
	signcalc(cpu, cpu->x);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void dey(CPU6502 *cpu, AddressingMode mode) { // Decrement y register, NZ
	(void) mode;
	cpu->y--;
	zerocalc(cpu, cpu->y);
	signcalc(cpu, cpu->y);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void eor(CPU6502 *cpu, AddressingMode mode) { // Bitwise exclusive or, NZ
	uint8_t operand = readOperand(cpu, mode);
	uint16_t result = (uint16_t)cpu->a ^ operand;
	zerocalc(cpu, result);
	signcalc(cpu, result);
	cpu->a = result;
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void inc(CPU6502 *cpu, AddressingMode mode) { // Increment memory, NZ
	if (mode == ACCUMULATOR) {
		cpu->a++;
		zerocalc(cpu, cpu->a);
		signcalc(cpu, cpu->a);
	} else {
		uint16_t eaddr = effectiveAddress(cpu, mode);
		uint8_t operand = readMem(cpu, eaddr);
		uint16_t result = (uint16_t)operand + 1;
		zerocalc(cpu, result);
		signcalc(cpu, result);
		writeMem(cpu, eaddr, result);
	}
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void inx(CPU6502 *cpu, AddressingMode mode) { // Increment x register, NZ
	(void) mode;
	cpu->x++;
	zerocalc(cpu, cpu->x);
	signcalc(cpu, cpu->x);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void iny(CPU6502 *cpu, AddressingMode mode) { // Increment y register, NZ
	(void) mode;
	cpu->y++;
	zerocalc(cpu, cpu->y);
	signcalc(cpu, cpu->y);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void jmp(CPU6502 *cpu, AddressingMode mode) { // Jump
	cpu->pc = effectiveAddress(cpu, mode);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void jsr(CPU6502 *cpu, AddressingMode mode) { // Jump in subroutine
	uint16_t eaddr = effectiveAddress(cpu, mode);
	pushWord(cpu, cpu->pc - 1);
	cpu->pc = eaddr;
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void lda(CPU6502 *cpu, AddressingMode mode) { // Load accumulator, NZ
	cpu->a = readOperand(cpu, mode);
	zerocalc(cpu, cpu->a);
	signcalc(cpu, cpu->a);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void ldx(CPU6502 *cpu, AddressingMode mode) { // Load x register, NZ
	cpu->x = readOperand(cpu, mode);
	zerocalc(cpu, cpu->x);
	signcalc(cpu, cpu->x);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void ldy(CPU6502 *cpu, AddressingMode mode) { // Load y register, NZ
	cpu->y = readOperand(cpu, mode);
	signcalc(cpu, cpu->y);
	zerocalc(cpu, cpu->y);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void lsr(CPU6502 *cpu, AddressingMode mode) { // Logical shift right, NZC
	uint16_t eaddr = effectiveAddress(cpu, mode);
	uint8_t operand = (mode == ACCUMULATOR) ? cpu->a : readMem(cpu, eaddr);
	uint16_t result = (uint16_t)operand >> 1;
	set_flag(cpu, F_CARRY, operand & 0x01);
	zerocalc(cpu, result);
	signcalc(cpu, result);
	if (mode == ACCUMULATOR) cpu->a = result;
	else writeMem(cpu, eaddr, result);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void nop(CPU6502 *cpu, AddressingMode mode) { // No operation
	(void) cpu;
	(void) mode;
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void ora(CPU6502 *cpu, AddressingMode mode) { // Bitwise OR with accumulator, NZ
	uint8_t operand = readOperand(cpu, mode);
	uint16_t result = (uint16_t)cpu->a | operand;
	zerocalc(cpu, result);
	signcalc(cpu, result);
	cpu->a = result;
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void pha(CPU6502 *cpu, AddressingMode mode) { // Push accumulator
	(void) mode;
	pushByte(cpu, cpu->a);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void php(CPU6502 *cpu, AddressingMode mode) { // Push processor status
	(void) mode;
	pushByte(cpu, cpu->pf | F_BREAK);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void pla(CPU6502 *cpu, AddressingMode mode) { // Pull accumulator, ??
	(void) mode;
	cpu->a = popByte(cpu);
	zerocalc(cpu, cpu->a);
	signcalc(cpu, cpu->a);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void plp(CPU6502 *cpu, AddressingMode mode) { // Pull processor status, ALL
	(void) mode;
	uint8_t pf = popByte(cpu);
	cpu->pf = (pf | F_UNUSED) & 0xEF; // Force masking out the BREAK flag
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void rol(CPU6502 *cpu, AddressingMode mode) { // Rotate left, NZC
	uint16_t eaddr = effectiveAddress(cpu, mode);
	uint8_t operand = (mode == ACCUMULATOR) ? cpu->a : readMem(cpu, eaddr);
	uint16_t result = (operand << 1) | (cpu->pf & F_CARRY);
	carrycalc(cpu, result);
	zerocalc(cpu, result);
	signcalc(cpu, result);
	if (mode == ACCUMULATOR) cpu->a = result;
	else writeMem(cpu, eaddr, result);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void ror(CPU6502 *cpu, AddressingMode mode) { // Rotate right, NZC
	uint16_t eaddr = effectiveAddress(cpu, mode);
	uint8_t operand = (mode == ACCUMULATOR) ? cpu->a : readMem(cpu, eaddr);
	uint16_t result = (operand >> 1) | ((cpu->pf & F_CARRY) << 7);
	set_flag(cpu, F_CARRY, operand & 0X01);
	zerocalc(cpu, result);
	signcalc(cpu, result);
	if (mode == ACCUMULATOR) cpu->a = result;
	else writeMem(cpu, eaddr, result);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void rti(CPU6502 *cpu, AddressingMode mode) { // Return from interrupt, ALL
	(void) mode;
	cpu->pf = (popByte(cpu) | F_UNUSED) & 0xEF; // Force masking out the BREAK flag
	cpu->pc = popWord(cpu);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void rts(CPU6502 *cpu, AddressingMode mode) { // Return from subroutine
	(void) mode;
	cpu->pc = popWord(cpu) + 1;
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void sbc(CPU6502 *cpu, AddressingMode mode) { // Subtract with carry, NVZC
	uint8_t operand = readOperand(cpu, mode);
	uint16_t result = (uint16_t)cpu->a - operand - (has_flag(cpu, F_CARRY) ? 0 : 1);
	if (has_flag(cpu, F_DECIMAL)) {
		uint8_t al = (cpu->a & 0x0F) - (operand & 0x0F) - (has_flag(cpu, F_CARRY) ? 0 : 1);
		uint8_t ah = (cpu->a >> 4) - (operand >> 4);
		if (al & 0x10) {
			al -= 6;
			ah--;
		}
		if (ah & 0x10) ah -= 6;
		carrycalc(cpu, ~result);
		set_flag(cpu, F_OVERFLOW, ((cpu->a ^ result) & 0x80) && ((cpu->a ^ operand) & 0x80));
		set_flag(cpu, F_ZERO, result == 0);
		cpu->a = (ah << 4) | (al & 0x0f);
		set_flag(cpu, F_NEGATIVE, (cpu->a & F_NEGATIVE) == F_NEGATIVE);
		//cpu->halted = true;
	} else {
		carrycalc(cpu, ~result);
		set_flag(cpu, F_OVERFLOW, ((cpu->a ^ result) & 0x80) && ((cpu->a ^ operand) & 0x80));
		cpu->a = result & 0xFF;
		set_flag(cpu, F_ZERO, cpu->a == 0);
		set_flag(cpu, F_NEGATIVE, (cpu->a & F_NEGATIVE) == F_NEGATIVE);
	}
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void sec(CPU6502 *cpu, AddressingMode mode) { // Set carry, C
	(void) mode;
	set_flag(cpu, F_CARRY, true);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void sed(CPU6502 *cpu, AddressingMode mode) { // Set decimal, D
	(void) mode;
	set_flag(cpu, F_DECIMAL, true);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void sei(CPU6502 *cpu, AddressingMode mode) { // Set interrupt, I
	(void) mode;
	set_flag(cpu, F_INTERRUPT, true);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void sta(CPU6502 *cpu, AddressingMode mode) { // Store accumulator
	uint16_t eaddr = effectiveAddress(cpu, mode);
	writeMem(cpu, eaddr, cpu->a);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void stx(CPU6502 *cpu, AddressingMode mode) { // Store x register
	uint16_t eaddr = effectiveAddress(cpu, mode);
	writeMem(cpu, eaddr, cpu->x);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void sty(CPU6502 *cpu, AddressingMode mode) { // Store y register
	uint16_t eaddr = effectiveAddress(cpu, mode);
	writeMem(cpu, eaddr, cpu->y);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void tax(CPU6502 *cpu, AddressingMode mode) { // Transfer accumulator to x register, NZ
	(void) mode;
	cpu->x = cpu->a;
	zerocalc(cpu, cpu->x);
	signcalc(cpu, cpu->x);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void tay(CPU6502 *cpu, AddressingMode mode) { // Transfer accumulator to y register, NZ
	(void) mode;
	cpu->y = cpu->a;
	zerocalc(cpu, cpu->y);
	signcalc(cpu, cpu->y);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void tsx(CPU6502 *cpu, AddressingMode mode) { // Transfer stack pointer to x register
	(void) mode;
	cpu->x = cpu->sp;
	zerocalc(cpu, cpu->x);
	signcalc(cpu, cpu->x);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void txa(CPU6502 *cpu, AddressingMode mode) { // Transfer x register to accumulator, NZ
	(void) mode;
	cpu->a = cpu->x;
	zerocalc(cpu, cpu->a);
	signcalc(cpu, cpu->a);
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void txs(CPU6502 *cpu, AddressingMode mode) { // Transfer x register to stack pointer
	(void) mode;
	cpu->sp = cpu->x;
}

#ifdef CPU6502_STATIC_INLINE
static inline
#endif
void tya(CPU6502 *cpu, AddressingMode mode) { // Transfer y register to accumulator, NZ
	(void) mode;
	cpu->a = cpu->y;
	zerocalc(cpu, cpu->y);
	signcalc(cpu, cpu->y);
}

#ifndef CPU6502_USE_SWITCH
static const Instruction instructionSet[256] = {
	[0x00] = { .execute = brk, .name = "BRK", .mode = IMPLIED },
	[0x01] = { .execute = ora, .name = "ORA", .mode = INDIRECTX },
	[0x05] = { .execute = ora, .name = "ORA", .mode = ZEROPAGE },
	[0x06] = { .execute = asl, .name = "ASL", .mode = ZEROPAGE },
	[0x08] = { .execute = php, .name = "PHP", .mode = IMPLIED },
	[0x09] = { .execute = ora, .name = "ORA", .mode = IMMEDIATE },
	[0x0A] = { .execute = asl, .name = "ASL", .mode = ACCUMULATOR },
	[0x0D] = { .execute = ora, .name = "ORA", .mode = ABSOLUTE },
	[0x0E] = { .execute = asl, .name = "ASL", .mode = ABSOLUTE },

	[0x10] = { .execute = bpl, .name = "BPL", .mode = RELATIVE },
	[0x11] = { .execute = ora, .name = "ORA", .mode = INDIRECTY },
	[0x15] = { .execute = ora, .name = "ORA", .mode = ZEROPAGEX },
	[0x16] = { .execute = asl, .name = "ASL", .mode = ZEROPAGEX },
	[0x18] = { .execute = clc, .name = "CLC", .mode = IMPLIED },
	[0x19] = { .execute = ora, .name = "ORA", .mode = ABSOLUTEY },
	[0x1D] = { .execute = ora, .name = "ORA", .mode = ABSOLUTEX },
	[0x1E] = { .execute = asl, .name = "ASL", .mode = ABSOLUTEX },

	[0x20] = { .execute = jsr, .name = "JSR", .mode = ABSOLUTE },
	[0x21] = { .execute = and, .name = "AND", .mode = INDIRECTX },
	[0x24] = { .execute = bit, .name = "BIT", .mode = ZEROPAGE },
	[0x25] = { .execute = and, .name = "AND", .mode = ZEROPAGE },
	[0x26] = { .execute = rol, .name = "ROL", .mode = ZEROPAGE },
	[0x28] = { .execute = plp, .name = "PLP", .mode = IMPLIED },
	[0x29] = { .execute = and, .name = "AND", .mode = IMMEDIATE },
	[0x2A] = { .execute = rol, .name = "ROL", .mode = ACCUMULATOR },
	[0x2C] = { .execute = bit, .name = "BIT", .mode = ABSOLUTE },
	[0x2D] = { .execute = and, .name = "AND", .mode = ABSOLUTE },
	[0x2E] = { .execute = rol, .name = "ROL", .mode = ABSOLUTE },

	[0x30] = { .execute = bmi, .name = "BMI", .mode = RELATIVE },
	[0x31] = { .execute = and, .name = "AND", .mode = INDIRECTY },
	[0x35] = { .execute = and, .name = "AND", .mode = ZEROPAGEX },
	[0x36] = { .execute = rol, .name = "ROL", .mode = ZEROPAGEX },
	[0x38] = { .execute = sec, .name = "SEC", .mode = IMPLIED },
	[0x39] = { .execute = and, .name = "AND", .mode = ABSOLUTEY },
	[0x3D] = { .execute = and, .name = "AND", .mode = ABSOLUTEX },
	[0x3E] = { .execute = rol, .name = "ROL", .mode = ABSOLUTEX },

	[0x40] = { .execute = rti, .name = "RTI", .mode = IMPLIED },
	[0x41] = { .execute = eor, .name = "EOR", .mode = INDIRECTX },
	[0x45] = { .execute = eor, .name = "EOR", .mode = ZEROPAGE },
	[0x46] = { .execute = lsr, .name = "LSR", .mode = ZEROPAGE },
	[0x48] = { .execute = pha, .name = "PHA", .mode = IMPLIED },
	[0x49] = { .execute = eor, .name = "EOR", .mode = IMMEDIATE },
	[0x4A] = { .execute = lsr, .name = "LSR", .mode = ACCUMULATOR },
	[0x4C] = { .execute = jmp, .name = "JMP", .mode = ABSOLUTE },
	[0x4D] = { .execute = eor, .name = "EOR", .mode = ABSOLUTE },
	[0x4E] = { .execute = lsr, .name = "LSR", .mode = ABSOLUTE },

	[0x50] = { .execute = bvc, .name = "BVC", .mode = RELATIVE },
	[0x51] = { .execute = eor, .name = "EOR", .mode = INDIRECTY },
	[0x55] = { .execute = eor, .name = "EOR", .mode = ZEROPAGEX },
	[0x56] = { .execute = lsr, .name = "LSR", .mode = ZEROPAGEX },
	[0x58] = { .execute = cli, .name = "CLI", .mode = IMPLIED },
	[0x59] = { .execute = eor, .name = "EOR", .mode = ABSOLUTEY },
	[0x5D] = { .execute = eor, .name = "EOR", .mode = ABSOLUTEX },
	[0x5E] = { .execute = lsr, .name = "LSR", .mode = ABSOLUTEX },

	[0x60] = { .execute = rts, .name = "RTS", .mode = IMPLIED },
	[0x61] = { .execute = adc, .name = "ADC", .mode = INDIRECTX },
	[0x65] = { .execute = adc, .name = "ADC", .mode = ZEROPAGE },
	[0x66] = { .execute = ror, .name = "ROR", .mode = ZEROPAGE },
	[0x68] = { .execute = pla, .name = "PLA", .mode = IMPLIED },
	[0x69] = { .execute = adc, .name = "ADC", .mode = IMMEDIATE },
	[0x6A] = { .execute = ror, .name = "ROR", .mode = ACCUMULATOR },
	[0x6C] = { .execute = jmp, .name = "JMP", .mode = INDIRECT },
	[0x6D] = { .execute = adc, .name = "ADC", .mode = ABSOLUTE },
	[0x6E] = { .execute = ror, .name = "ROR", .mode = ABSOLUTE },

	[0x70] = { .execute = bvs, .name = "BVS", .mode = RELATIVE },
	[0x71] = { .execute = adc, .name = "ADC", .mode = INDIRECTY },
	[0x75] = { .execute = adc, .name = "ADC", .mode = ZEROPAGEX },
	[0x76] = { .execute = ror, .name = "ROR", .mode = ZEROPAGEX },
	[0x78] = { .execute = sei, .name = "SEI", .mode = IMPLIED },
	[0x79] = { .execute = adc, .name = "ADC", .mode = ABSOLUTEY },
	[0x7D] = { .execute = adc, .name = "ADC", .mode = ABSOLUTEX },
	[0x7E] = { .execute = ror, .name = "ROR", .mode = ABSOLUTEX },

	[0x81] = { .execute = sta, .name = "STA", .mode = INDIRECTX },
	[0x84] = { .execute = sty, .name = "STY", .mode = ZEROPAGE },
	[0x85] = { .execute = sta, .name = "STA", .mode = ZEROPAGE },
	[0x86] = { .execute = stx, .name = "STX", .mode = ZEROPAGE },
	[0x88] = { .execute = dey, .name = "DEY", .mode = IMPLIED },
	[0x8A] = { .execute = txa, .name = "TXA", .mode = IMPLIED },
	[0x8C] = { .execute = sty, .name = "STY", .mode = ABSOLUTE },
	[0x8D] = { .execute = sta, .name = "STA", .mode = ABSOLUTE },
	[0x8E] = { .execute = stx, .name = "STX", .mode = ABSOLUTE },

	[0x90] = { .execute = bcc, .name = "BCC", .mode = RELATIVE },
	[0x91] = { .execute = sta, .name = "STA", .mode = INDIRECTY },
	[0x94] = { .execute = sty, .name = "STY", .mode = ZEROPAGEX },
	[0x95] = { .execute = sta, .name = "STA", .mode = ZEROPAGEX },
	[0x96] = { .execute = stx, .name = "STX", .mode = ZEROPAGEY },
	[0x98] = { .execute = tya, .name = "TYA", .mode = IMPLIED },
	[0x99] = { .execute = sta, .name = "STA", .mode = ABSOLUTEY },
	[0x9A] = { .execute = txs, .name = "TXS", .mode = IMPLIED },
	[0x9D] = { .execute = sta, .name = "STA", .mode = ABSOLUTEX },

	[0xA0] = { .execute = ldy, .name = "LDY", .mode = IMMEDIATE },
	[0xA1] = { .execute = lda, .name = "LDA", .mode = INDIRECTX },
	[0xA2] = { .execute = ldx, .name = "LDX", .mode = IMMEDIATE },
	[0xA4] = { .execute = ldy, .name = "LDY", .mode = ZEROPAGE },
	[0xA5] = { .execute = lda, .name = "LDA", .mode = ZEROPAGE },
	[0xA6] = { .execute = ldx, .name = "LDX", .mode = ZEROPAGE },
	[0xA8] = { .execute = tay, .name = "TAY", .mode = IMPLIED },
	[0xA9] = { .execute = lda, .name = "LDA", .mode = IMMEDIATE },
	[0xAA] = { .execute = tax, .name = "TAX", .mode = IMPLIED },
	[0xAC] = { .execute = ldy, .name = "LDY", .mode = ABSOLUTE },
	[0xAD] = { .execute = lda, .name = "LDA", .mode = ABSOLUTE },
	[0xAE] = { .execute = ldx, .name = "LDX", .mode = ABSOLUTE },

	[0xB0] = { .execute = bcs, .name = "BCS", .mode = RELATIVE },
	[0xB1] = { .execute = lda, .name = "LDA", .mode = INDIRECTY },
	[0xB4] = { .execute = ldy, .name = "LDY", .mode = ZEROPAGEX },
	[0xB5] = { .execute = lda, .name = "LDA", .mode = ZEROPAGEX },
	[0xB6] = { .execute = ldx, .name = "LDX", .mode = ZEROPAGEY },
	[0xB8] = { .execute = clv, .name = "CLV", .mode = IMPLIED },
	[0xB9] = { .execute = lda, .name = "LDA", .mode = ABSOLUTEY },
	[0xBA] = { .execute = tsx, .name = "TSX", .mode = IMPLIED },
	[0xBC] = { .execute = ldy, .name = "LDY", .mode = ABSOLUTEX },
	[0xBD] = { .execute = lda, .name = "LDA", .mode = ABSOLUTEX },
	[0xBE] = { .execute = ldx, .name = "LDX", .mode = ABSOLUTEY },

	[0xC0] = { .execute = cpy, .name = "CPY", .mode = IMMEDIATE },
	[0xC1] = { .execute = cmp, .name = "CMP", .mode = INDIRECTX },
	[0xC4] = { .execute = cpy, .name = "CPY", .mode = ZEROPAGE },
	[0xC5] = { .execute = cmp, .name = "CMP", .mode = ZEROPAGE },
	[0xC6] = { .execute = dec, .name = "DEC", .mode = ZEROPAGE },
	[0xC8] = { .execute = iny, .name = "INY", .mode = IMPLIED },
	[0xC9] = { .execute = cmp, .name = "CMP", .mode = IMMEDIATE },
	[0xCA] = { .execute = dex, .name = "DEX", .mode = IMPLIED },
	[0xCC] = { .execute = cpy, .name = "CPY", .mode = ABSOLUTE },
	[0xCD] = { .execute = cmp, .name = "CMP", .mode = ABSOLUTE },
	[0xCE] = { .execute = dec, .name = "DEC", .mode = ABSOLUTE },

	[0xD0] = { .execute = bne, .name = "BNE", .mode = RELATIVE },
	[0xD1] = { .execute = cmp, .name = "CMP", .mode = INDIRECTY },
	[0xD5] = { .execute = cmp, .name = "CMP", .mode = ZEROPAGEX },
	[0xD6] = { .execute = dec, .name = "DEC", .mode = ZEROPAGEX },
	[0xD8] = { .execute = cld, .name = "CLD", .mode = IMPLIED },
	[0xD9] = { .execute = cmp, .name = "CMP", .mode = ABSOLUTEY },
	[0xDD] = { .execute = cmp, .name = "CMP", .mode = ABSOLUTEX },
	[0xDE] = { .execute = dec, .name = "DEC", .mode = ABSOLUTEX },
	[0xE0] = { .execute = cpx, .name = "CPX", .mode = IMMEDIATE },
	[0xE1] = { .execute = sbc, .name = "SBC", .mode = INDIRECTX },
	[0xE4] = { .execute = cpx, .name = "CPX", .mode = ZEROPAGE },
	[0xE5] = { .execute = sbc, .name = "SBC", .mode = ZEROPAGE },
	[0xE6] = { .execute = inc, .name = "INC", .mode = ZEROPAGE },
	[0xE8] = { .execute = inx, .name = "INX", .mode = IMPLIED },
	[0xE9] = { .execute = sbc, .name = "SBC", .mode = IMMEDIATE },
	[0xEA] = { .execute = nop, .name = "NOP", .mode = IMPLIED },
	[0xEC] = { .execute = cpx, .name = "CPX", .mode = ABSOLUTE },
	[0xED] = { .execute = sbc, .name = "SBC", .mode = ABSOLUTE },
	[0xEE] = { .execute = inc, .name = "INC", .mode = ABSOLUTE },

	[0xF0] = { .execute = beq, .name = "BEQ", .mode = RELATIVE },
	[0xF1] = { .execute = sbc, .name = "SBC", .mode = INDIRECTY },
	[0xF5] = { .execute = sbc, .name = "SBC", .mode = ZEROPAGEX },
	[0xF6] = { .execute = inc, .name = "INC", .mode = ZEROPAGEX },
	[0xF8] = { .execute = sed, .name = "SED", .mode = IMPLIED },
	[0xF9] = { .execute = sbc, .name = "SBC", .mode = ABSOLUTEY },
	[0xFD] = { .execute = sbc, .name = "SBC", .mode = ABSOLUTEX },
	[0xFE] = { .execute = inc, .name = "INC", .mode = ABSOLUTEX },
};
#endif

//------------------------------------------------------------------------------
#ifdef CPU6502_USE_SWITCH
static inline void executeInstruction(CPU6502 *cpu, uint8_t opcode) {
	switch (opcode) {
		case 0x00:
			brk(cpu, IMPLIED); 
			break;
		case 0x01:
			ora(cpu, INDIRECTX); 
			break;
		case 0x05:
			ora(cpu, ZEROPAGE); 
			break;
		case 0x06:
			asl(cpu, ZEROPAGE); 
			break;
		case 0x08:
			php(cpu, IMPLIED); 
			break;
		case 0x09:
			ora(cpu, IMMEDIATE); 
			break;
		case 0x0A:
			asl(cpu, ACCUMULATOR); 
			break;
		case 0x0D:
			ora(cpu, ABSOLUTE); 
			break;
		case 0x0E:
			asl(cpu, ABSOLUTE); 
			break;
		case 0x10:
			bpl(cpu, RELATIVE); 
			break;
		case 0x11:
			ora(cpu, INDIRECTY); 
			break;
		case 0x15:
			ora(cpu, ZEROPAGEX); 
			break;
		case 0x16:
			asl(cpu, ZEROPAGEX); 
			break;
		case 0x18:
			clc(cpu, IMPLIED); 
			break;
		case 0x19:
			ora(cpu, ABSOLUTEY); 
			break;
		case 0x1D:
			ora(cpu, ABSOLUTEX); 
			break;
		case 0x1E:
			asl(cpu, ABSOLUTEX); 
			break;
		case 0x20:
			jsr(cpu, ABSOLUTE); 
			break;
		case 0x21:
			and(cpu, INDIRECTX); 
			break;
		case 0x24:
			bit(cpu, ZEROPAGE); 
			break;
		case 0x25:
			and(cpu, ZEROPAGE); 
			break;
		case 0x26:
			rol(cpu, ZEROPAGE); 
			break;
		case 0x28:
			plp(cpu, IMPLIED); 
			break;
		case 0x29:
			and(cpu, IMMEDIATE); 
			break;
		case 0x2A:
			rol(cpu, ACCUMULATOR); 
			break;
		case 0x2C:
			bit(cpu, ABSOLUTE); 
			break;
		case 0x2D:
			and(cpu, ABSOLUTE); 
			break;
		case 0x2E:
			rol(cpu, ABSOLUTE); 
			break;
		case 0x30:
			bmi(cpu, RELATIVE);
			break;
		case 0x31:
			and(cpu, INDIRECTY); 
			break;
		case 0x35:
			and(cpu, ZEROPAGEX); 
			break;
		case 0x36:
			rol(cpu, ZEROPAGEX); 
			break;
		case 0x38:
			sec(cpu, IMPLIED); 
			break;
		case 0x39:
			and(cpu, ABSOLUTEY); 
			break;
		case 0x3D:
			and(cpu, ABSOLUTEX); 
			break;
		case 0x3E:
			rol(cpu, ABSOLUTEX); 
			break;
		case 0x40:
			rti(cpu, IMPLIED); 
			break;
		case 0x41:
			eor(cpu, INDIRECTX); 
			break;
		case 0x45:
			eor(cpu, ZEROPAGE); 
			break;
		case 0x46:
			lsr(cpu, ZEROPAGE); 
			break;
		case 0x48:
			pha(cpu, IMPLIED); 
			break;
		case 0x49:
			eor(cpu, IMMEDIATE); 
			break;
		case 0x4A:
			lsr(cpu, ACCUMULATOR); 
			break;
		case 0x4C:
			jmp(cpu, ABSOLUTE); 
			break;
		case 0x4D:
			eor(cpu, ABSOLUTE); 
			break;
		case 0x4E:
			lsr(cpu, ABSOLUTE); 
			break;
		case 0x50:
			bvc(cpu, RELATIVE); 
			break;
		case 0x51:
			eor(cpu, INDIRECTY); 
			break;
		case 0x55:
			eor(cpu, ZEROPAGEX); 
			break;
		case 0x56:
			lsr(cpu, ZEROPAGEX); 
			break;
		case 0x58:
			cli(cpu, IMPLIED);
			break;
		case 0x59:
			eor(cpu, ABSOLUTEY);
			break;
		case 0x5D:
			eor(cpu, ABSOLUTEX); 
			break;
		case 0x5E:
			lsr(cpu, ABSOLUTEX); 
			break;
		case 0x60:
			rts(cpu, IMPLIED); 
			break;
		case 0x61:
			adc(cpu, INDIRECTX); 
			break;
		case 0x65:
			adc(cpu, ZEROPAGE); 
			break;
		case 0x66:
			ror(cpu, ZEROPAGE); 
			break;
		case 0x68:
			pla(cpu, IMPLIED); 
			break;
		case 0x69:
			adc(cpu, IMMEDIATE); 
			break;
		case 0x6A:
			ror(cpu, ACCUMULATOR); 
			break;
		case 0x6C:
			jmp(cpu, INDIRECT); 
			break;
		case 0x6D:
			adc(cpu, ABSOLUTE); 
			break;
		case 0x6E:
			ror(cpu, ABSOLUTE); 
			break;
		case 0x70:
			bvs(cpu, RELATIVE); 
			break;
		case 0x71:
			adc(cpu, INDIRECTY); 
			break;
		case 0x75:
			adc(cpu, ZEROPAGEX); 
			break;
		case 0x76:
			ror(cpu, ZEROPAGEX); 
			break;
		case 0x78:
			sei(cpu, IMPLIED); 
			break;
		case 0x79:
			adc(cpu, ABSOLUTEY); 
			break;
		case 0x7D:
			adc(cpu, ABSOLUTEX); 
			break;
		case 0x7E:
			ror(cpu, ABSOLUTEX); 
			break;
		case 0x81:
			sta(cpu, INDIRECTX); 
			break;
		case 0x84:
			sty(cpu, ZEROPAGE); 
			break;
		case 0x85:
			sta(cpu, ZEROPAGE); 
			break;
		case 0x86:
			stx(cpu, ZEROPAGE); 
			break;
		case 0x88:
			dey(cpu, IMPLIED); 
			break;
		case 0x8A:
			txa(cpu, IMPLIED); 
			break;
		case 0x8C:
			sty(cpu, ABSOLUTE);
			break;
		case 0x8D:
			sta(cpu, ABSOLUTE); 
			break;
		case 0x8E:
			stx(cpu, ABSOLUTE); 
			break;
		case 0x90:
			bcc(cpu, RELATIVE); 
			break;
		case 0x91:
			sta(cpu, INDIRECTY); 
			break;
		case 0x94:
			sty(cpu, ZEROPAGEX); 
			break;
		case 0x95:
			sta(cpu, ZEROPAGEX); 
			break;
		case 0x96:
			stx(cpu, ZEROPAGEY); 
			break;
		case 0x98:
			tya(cpu, IMPLIED); 
			break;
		case 0x99:
			sta(cpu, ABSOLUTEY); 
			break;
		case 0x9A:
			txs(cpu, IMPLIED); 
			break;
		case 0x9D:
			sta(cpu, ABSOLUTEX); 
			break;
		case 0xA0:
			ldy(cpu, IMMEDIATE);
			break;
		case 0xA1:
			lda(cpu, INDIRECTX); 
			break;
		case 0xA2:
			ldx(cpu, IMMEDIATE); 
			break;
		case 0xA4:
			ldy(cpu, ZEROPAGE); 
			break;
		case 0xA5:
			lda(cpu, ZEROPAGE); 
			break;
		case 0xA6:
			ldx(cpu, ZEROPAGE); 
			break;
		case 0xA8:
			tay(cpu, IMPLIED); 
			break;
		case 0xA9:
			lda(cpu, IMMEDIATE); 
			break;
		case 0xAA:
			tax(cpu, IMPLIED); 
			break;
		case 0xAC:
			ldy(cpu, ABSOLUTE); 
			break;
		case 0xAD:
			lda(cpu, ABSOLUTE); 
			break;
		case 0xAE:
			ldx(cpu, ABSOLUTE); 
			break;
		case 0xB0:
			bcs(cpu, RELATIVE); 
			break;
		case 0xB1:
			lda(cpu, INDIRECTY); 
			break;
		case 0xB4:
			ldy(cpu, ZEROPAGEX); 
			break;
		case 0xB5:
			lda(cpu, ZEROPAGEX); 
			break;
		case 0xB6:
			ldx(cpu, ZEROPAGEY); 
			break;
		case 0xB8:
			clv(cpu, IMPLIED); 
			break;
		case 0xB9:
			lda(cpu, ABSOLUTEY); 
			break;
		case 0xBA:
			tsx(cpu, IMPLIED); 
			break;
		case 0xBC:
			ldy(cpu, ABSOLUTEX); 
			break;
		case 0xBD:
			lda(cpu, ABSOLUTEX); 
			break;
		case 0xBE:
			ldx(cpu, ABSOLUTEY); 
			break;
		case 0xC0:
			cpy(cpu, IMMEDIATE); 
			break;
		case 0xC1:
			cmp(cpu, INDIRECTX); 
			break;
		case 0xC4:
			cpy(cpu, ZEROPAGE); 
			break;
		case 0xC5:
			cmp(cpu, ZEROPAGE); 
			break;
		case 0xC6:
			dec(cpu, ZEROPAGE); 
			break;
		case 0xC8:
			iny(cpu, IMPLIED); 
			break;
		case 0xC9:
			cmp(cpu, IMMEDIATE); 
			break;
		case 0xCA:
			dex(cpu, IMPLIED); 
			break;
		case 0xCC:
			cpy(cpu, ABSOLUTE); 
			break;
		case 0xCD:
			cmp(cpu, ABSOLUTE); 
			break;
		case 0xCE:
			dec(cpu, ABSOLUTE); 
			break;
		case 0xD0:
			bne(cpu, RELATIVE); 
			break;
		case 0xD1:
			cmp(cpu, INDIRECTY); 
			break;
		case 0xD5:
			cmp(cpu, ZEROPAGEX); 
			break;
		case 0xD6:
			dec(cpu, ZEROPAGEX); 
			break;
		case 0xD8:
			cld(cpu, IMPLIED);
			break;
		case 0xD9:
			cmp(cpu, ABSOLUTEY); 
			break;
		case 0xDD:
			cmp(cpu, ABSOLUTEX); 
			break;
		case 0xDE:
			dec(cpu, ABSOLUTEX); 
			break;
		case 0xE0:
			cpx(cpu, IMMEDIATE); 
			break;
		case 0xE1:
			sbc(cpu, INDIRECTX); 
			break;
		case 0xE4:
			cpx(cpu, ZEROPAGE); 
			break;
		case 0xE5:
			sbc(cpu, ZEROPAGE); 
			break;
		case 0xE6:
			inc(cpu, ZEROPAGE); 
			break;
		case 0xE8:
			inx(cpu, IMPLIED); 
			break;
		case 0xE9:
			sbc(cpu, IMMEDIATE); 
			break;
		case 0xEA:
			nop(cpu, IMPLIED); 
			break;
		case 0xEC:
			cpx(cpu, ABSOLUTE); 
			break;
		case 0xED:
			sbc(cpu, ABSOLUTE); 
			break;
		case 0xEE:
			inc(cpu, ABSOLUTE); 
			break;
		case 0xF0:
			beq(cpu, RELATIVE); 
			break;
		case 0xF1:
			sbc(cpu, INDIRECTY); 
			break;
		case 0xF5:
			sbc(cpu, ZEROPAGEX); 
			break;
		case 0xF6:
			inc(cpu, ZEROPAGEX); 
			break;
		case 0xF8:
			sed(cpu, IMPLIED); 
			break;
		case 0xF9:
			sbc(cpu, ABSOLUTEY); 
			break;
		case 0xFD:
			sbc(cpu, ABSOLUTEX); 
			break;
		case 0xFE:
			inc(cpu, ABSOLUTEX); 
			break;
		default: 
#ifdef CPU6502_DEBUG
            printf("%04X: Invalid opcode: %02X\n", cpu->pc - 1, opcode);
#endif
            cpu->halted = true;
	}
#ifdef CPU6502_DEBUG
    //if (cpu->debug && inst->mode == IMPLIED) printf("\n");
#endif
}
#else
void executeInstruction(CPU6502 *cpu, uint8_t opcode) {
	const Instruction *inst = &instructionSet[opcode];
#ifdef CPU6502_DEBUG
	if (cpu->debug) printf("%s ", inst->name);
#endif
	if (inst->execute == NULL) {
		cpu->halted = true;
#ifdef CPU6502_DEBUG
            printf("%04X: Invalid opcode: %02X\n", cpu->pc - 1, opcode);
#endif
		return;
	}
	inst->execute(cpu, inst->mode);
#ifdef CPU6502_DEBUG
	if (cpu->debug && inst->mode == IMPLIED) printf("\n");
#endif
}
#endif

static inline void executeInterrupt(CPU6502 *cpu, uint16_t interrupt) {
	pushWord(cpu, interrupt == cpu->pc);
	pushByte(cpu, cpu->pf);
	cpu->pc = readWord(cpu, IRQ);
	set_flag(cpu, F_INTERRUPT, true);
}

/*
 * Initialize the system
 */
#ifdef CPU6502_RAM_INTERNAL
void cpu6502_init(CPU6502 *cpu) {
#else
void cpu6502_init(CPU6502 *cpu, ReadFunc read, WriteFunc write) {
#endif
#ifdef CPU6502_DEBUG
    printf("[6502] Initialized\r\n");
#endif
    *cpu = (CPU6502){
        .sp = 0xFD,
        .pf = 0x20,
#ifdef CPU6502_RAM_INTERNAL
        .ram = kmalloc(65536),
#endif
#ifdef CPU6502_RAM_EXTERNAL
        .read_mem = read,
        .write_mem = write
#elif defined(CPU6502_FAST_DEVPOINTERS) || defined(CPU6502_SLOW_DEVPOINTERS)
        .deviceCount = 0,
#endif
#ifdef CPU6502_DEBUG
        .debug = true,
#endif
    };
    bzero(cpu->ram, 65536);
}

#ifdef CPU6502_RAM_INTERNAL
void cpu6502_load(CPU6502 *cpu, void *src, uint16_t addr, int32_t len) {
    if (addr + len <= 65536) {
#ifdef CPU6502_DEBUG
        printf("[6502] Loading %d bytes at %04X\r\n", len, addr);
#endif
        memmove(cpu->ram + addr, src, len);
    }
}
#endif

void cpu6502_reset(CPU6502 *cpu) {
#ifdef CPU6502_DEBUG
    printf("[6502] Resetting...\r\n");
#endif
    cpu->pc = readWord(cpu, RES);
#ifdef CPU6502_DEBUG
    printf("[6502] Ready to start at %04X\r\n", cpu->pc);
#endif
}

void cpu6502_step(CPU6502 *cpu) {
	if (cpu->halted) return;

#ifdef CPU6502_DEBUG
	if (cpu->debug) {
		//printf("a: %02X, x: %02X, y: %02X, sp: %02X, pf: %02X, pc: %04X  :  ", cpu->a, cpu->x, cpu->y, cpu->sp, cpu->pf, cpu->pc);
		printf("a: %02X, x: %02X, y: %02X, sp: %02X, pf: %c%c-B%c%c%c%c (%02X), pc: %04X  :  ",
			cpu->a,
			cpu->x,
			cpu->y,
			cpu->sp,
			has_flag(cpu, F_NEGATIVE) ? 'N' : 'n',
			has_flag(cpu, F_OVERFLOW) ? 'V' : 'c',
			has_flag(cpu, F_DECIMAL) ? 'D' : 'd',
			has_flag(cpu, F_INTERRUPT) ? 'I' : 'i',
			has_flag(cpu, F_ZERO) ? 'Z' : 'z',
			has_flag(cpu, F_CARRY) ? 'C' : 'c',
			cpu->pf,
			cpu->pc);
	}
#endif



    uint8_t opcode = readNext(cpu);
	executeInstruction(cpu, opcode);
	if (has_flag(cpu, F_BREAK)) {
		cpu->halted = true;
	}
	if (!has_flag(cpu, F_UNUSED)) {
		cpu->halted = true;
	}
}

bool cpu6502_device(CPU6502 *cpu, uint16_t start, uint16_t end, ReadFunc read, WriteFunc write) {
#if defined(CPU6502_FAST_DEVPOINTERS) || defined(CPU6502_SLOW_DEVPOINTERS)
    if (cpu->deviceCount >= CPU6502_MAX_DEVICES) return false;

    DEV6502 *dev = &cpu->devices[cpu->deviceCount++];
    dev->start = start;
    dev->end = end;
    dev->read_io = read;
    dev->write_io = write;
    return true;
#else
    (void) cpu; (void) start; (void) end; (void) read; (void) write;
    return false;
#endif
}
