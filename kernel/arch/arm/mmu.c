#include <stdint.h>
#include <arch/arm/mmu.h>
#include <arch/arm/initrd.h>

#define MMUTABLEBASE 0x00004000

extern void PUT32 ( unsigned int, unsigned int );
extern int start_mmu();
extern void invalidate_tlbs(void);

void cpsid_if(void) {
    asm volatile("cpsid if");
}

static inline void invalidate_icache(void) {
    asm volatile(
        "mcr p15, 0, r0, c7, c5, 0\n"   // invalidate entire I-cache
        ::: "r0"
    );
}

static inline void invalidate_dcache(void) {
    uint32_t c7format;
    for (uint32_t set = 0; set < 64; set++) {
        for (uint32_t way = 0; way < 4; way++) {
            c7format = (way << 30) | (set << 5);
            asm volatile(
                "mcr p15, 0, %0, c7, c6, 2\n"  // D-cache clean+invalidate by set/way
                :
                : "r"(c7format)
            );
        }
    }
}

static inline void invalidate_caches(void) {
    invalidate_icache();
    invalidate_dcache();
}

static inline void enable_bp(void) {
    asm volatile(
        "mrc p15, 0, r0, c1, c0, 0\n"
        "orr r0, r0, #(1 << 11)\n"   // branch prediction
        "mcr p15, 0, r0, c1, c0, 0\n"
        :::"r0"
    );
}

unsigned int mmu_section(unsigned int vadd, unsigned int padd, unsigned int flags) {
    unsigned int ra;
    unsigned int rb;
    unsigned int rc;

    ra=vadd>>20;
    rb=MMUTABLEBASE|(ra<<2);
    rc=(padd&0xFFF00000)|0xC00|flags|2;
    PUT32(rb,rc);
    return(0);
}

unsigned int mmu_small(unsigned int vadd, unsigned int padd, unsigned int flags, unsigned int mmubase) {
    unsigned int ra;
    unsigned int rb;
    unsigned int rc;

    ra=vadd>>20;
    rb=MMUTABLEBASE|(ra<<2);
    rc=(mmubase&0xFFFFFC00)/*|(domain<<5)*/|1;
    //hexstrings(rb); hexstring(rc);
    PUT32(rb,rc); //first level descriptor
    ra=(vadd>>12)&0xFF;
    rb=(mmubase&0xFFFFFC00)|(ra<<2);
    rc=(padd&0xFFFFF000)|(0xFF0)|flags|2;
    //hexstrings(rb); hexstring(rc);
    PUT32(rb,rc); //second level descriptor
    return(0);
}

void mmu_init_fb(void) {
    extern uint32_t fb_size;
    extern uint32_t fb_addr;
    if (fb_addr) {
        uint32_t fb_start = fb_addr & 0xFFF00000;
        uint32_t fb_end = (fb_addr + fb_size) & 0xFFF00000;
        for (unsigned int addr = fb_start; addr <= fb_end; addr += 0x00100000) {
            mmu_section(addr, addr, 0x0000|8|4);
        }
    }
}

void mmu_init_initrd(void) {
    extern initrd_t initrd;
    if (initrd.addr) {
        mmu_section(initrd.addr,initrd.addr,0x0000|8|4);
    }
    //mmu_section(0x1BFE0000, 0x1BFE0000, 0x0000);
    //0x1BFE0000
}

void mmu_init(void) {
    cpsid_if();
    //unsigned int ra;
    //for(ra=0;;ra+=0x00100000)
    //{
    //    mmu_section(ra,ra,0x0000);
    //    if(ra==0xFFF00000) break;
    //}
    mmu_section(0x00000000,0x00000000,0x0000|8|4);
    //mmu_section(0x00000000,0x00000000,0x0000);
    mmu_section(0x00100000,0x00100000,0x0000);
    mmu_section(0x00200000,0x00200000,0x0000);
    mmu_section(0x00300000,0x00300000,0x0000);
    
    mmu_init_fb();
    mmu_init_initrd();

    //peripherals
    mmu_section(0x20000000,0x20000000,0x0000); //NOT CACHED!
    mmu_section(0x20100000,0x20100000,0x0000); //NOT CACHED!
    mmu_section(0x20200000,0x20200000,0x0000); //NOT CACHED!

    start_mmu(MMUTABLEBASE,0x00000001|0x1000|0x0004); //[23]=0 subpages enabled = legacy ARMv4,v5 and v6
    invalidate_tlbs();
    invalidate_caches();
    enable_bp();
}
