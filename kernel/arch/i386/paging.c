#include <arch/i386/paging.h>
#include <arch/i386/isr.h>
#include <arch/i386/mm.h>

#include <stdio.h>
#include <stdlib.h>

#define MAP_FB_TO_4MB


#ifdef MAP_FB_TO_4MB
#include <kernel/fb.h>
#endif

// Straight from https://wiki.osdev.org/Setting_Up_Paging
// Adding adjustments to do different type of mappings...

// Add idea from https://wiki.osdev.org/Fractal_Page_Mapping once I understand this stuff


//static uint32_t phys_start;
//static uint32_t phys_end;
//static uint32_t phys_blocks;
//
//static uint32_t page_next;
//static uint32_t pages;

static uint32_t *kernel_directory;
static uint32_t *kernel_page_table;
static uint32_t *fb_page_table;

//static paddr_t kernel_pd_phys;

extern void paging_enable(void);
extern void pd_load(uint32_t*);

static void init_pd() {
	//paddr_t pd_phys = pmm_alloc_page();
	//kernel_directory = (uint32_t*)phys_to_virt(pd_phys);
	kernel_directory = (uint32_t*)page_get();
	//set each entry to not present
	for (int i = 0; i < 1024; i++) {
		// This sets the following flags to the pages:
		// - Supervisor: Only kernel-mode can access them
		// - Write Enabled: It can be both read from and written to
		// - Not Present: The page table is not present
		kernel_directory[i] = 0x00000002;
	}
	//kernel_pd_phys = pd_phys;
}

// Map physical address at virtual address
// Everything needs to be aligned for now!!!
static void vmap(uint32_t phys, uint32_t virt, uint32_t size, uint32_t *pd, uint32_t *pt) {
//static void vmap(uint32_t phys, uint32_t virt, uint32_t size, uint32_t *pd, uint32_t *pt, paddr_t pt_phys) {
	unsigned int idx = virt / 0x400000;
	unsigned int cnt = div2(size, 0x1000);
	for (unsigned int i = 0; i < cnt; i++) {
		pt[i] = (phys + (i * 0x1000)) | 3;
	}
	pd[idx] = ((unsigned int) pt) | 3;
	//pd[idx] = pt_phys | 3;
}

// Identity mapping a single page_table
static void ivmap(uint32_t from, uint32_t size, uint32_t *pd, uint32_t *pt) {
//static void ivmap(uint32_t from, uint32_t size, uint32_t *pd, uint32_t *pt, paddr_t pt_phys) {
	unsigned int idx = from / 0x400000;
	unsigned int cnt = div2(size, 0x1000);
	for (unsigned int i = 0; i < cnt; i++) {
		pt[i] = (from + (i * 0x1000)) | 3; // attributes: supervisor level, read/write, present.
	}
	pd[idx] = ((unsigned int) pt) | 3;
	//pd[idx] = pt_phys | 3;
}

static void init_fpt() {
	//paddr_t pt_phys = pmm_alloc_page();
	// holds the physical address where we want to start mapping these pages to.
	// in this case, we want to map these pages to the very beginning of memory.

	kernel_page_table = (uint32_t*)page_get();
	//kernel_page_table = (uint32_t*)phys_to_virt(pt_phys);

	ivmap(0, 0x400000, kernel_directory, kernel_page_table);
	//ivmap(0, 0x400000, kernel_directory, kernel_page_table, pt_phys);
//	//we will fill all 1024 entries in the table, mapping 4 megabytes
//	for (unsigned int i = 0; i < 1024; i++) {
//		// As the address is page aligned, it will always leave 12 bits zeroed.
//		// Those bits are used by the attributes ;)
//		first_page_table[i] = (i * 0x1000) | 3; // attributes: supervisor level, read/write, present.
//	}
//	page_directory[0] = ((unsigned int) first_page_table) | 3;
}

// Initialize enough tables at the right location to map the framebuffer memory region.
// Note that we only have a single table, only capable of mapping 4Mb.
static void init_fbpt(multiboot_info_t *mb_ptr) {
	fb_page_table = (uint32_t*)page_get();
	//paddr_t fbpt_phys = pmm_alloc_page();
	//fb_page_table = (uint32_t *)phys_to_virt(fbpt_phys);
	if (((mb_ptr->flags & MULTIBOOT_INFO_FRAMEBUFFER_INFO) == MULTIBOOT_INFO_FRAMEBUFFER_INFO) && (mb_ptr->framebuffer_type < 2)) {
		unsigned int fb_size = mb_ptr->framebuffer_width * mb_ptr->framebuffer_height * (mb_ptr->framebuffer_bpp / 8);
//		unsigned int fb_blocks = div2(fb_size, 0x1000);

//		__builtin_printf("At: %u, size: %u, blocks: %u\n", page_index, fb_size, fb_blocks);

//		for (unsigned int i = 0; i < fb_blocks; i++) {
//			// As the address is page aligned, it will always leave 12 bits zeroed.
//			// Those bits are used by the attributes ;)
//			fb_page_table[i] = (mb_ptr->framebuffer_addr + (i * 0x1000)) | 3; // attributes: supervisor level, read/write, present.
//		}
#ifndef MAP_FB_TO_4MB
//		page_directory[page_index] = ((unsigned int) fb_page_table) | 3;
		ivmap(mb_ptr->framebuffer_addr, fb_size, kernel_directory, fb_page_table);
		//ivmap(mb_ptr->framebuffer_addr, fb_size, kernel_directory, fb_page_table, fbpt_phys);
#else
		vmap(mb_ptr->framebuffer_addr, 0x400000, fb_size, kernel_directory, fb_page_table);
		//vmap(mb_ptr->framebuffer_addr, 0x400000, fb_size, kernel_directory, fb_page_table, fbpt_phys);
//		page_directory[1] = ((unsigned int) fb_page_table) | 3;
#endif
	}

}

void page_fault_handler(__attribute__((unused))  registers_t *regs) {
	// The faulting address is stored in the CR2 register.
	uint32_t faulting_addr;
	__asm__ __volatile__ ("mov %%cr2, %0" : "=r" (faulting_addr));

	// The error code gives us details of what happened.
	int present = !(regs->err_code & 0x1); // Page not present
	int rw = regs->err_code & 0x2;         // Write operation?
	int us = regs->err_code & 0x4;         // Processor was in user-mode?
	int reserved = regs->err_code & 0x8;   // Overwritten CPU-reserved bits of page entry?
	//int id = regs->err_code & 0x10;      // Caused by an instruction fetch?

	// Output an error message.
	printf("Page Fault exception ( ");
	if (present) {
		printf("present ");
	}
	if (rw) {
		printf("read-only ");
	}
	if (us) {
		printf("user-mode ");
	}
	if (reserved) {
		printf("reserved ");
	}
	printf(") at 0x%X, halting system\n", faulting_addr);

	for (;;) {
		__asm__ __volatile__ ("hlt");
	}
}

void init_paging(multiboot_info_t *mb_ptr) {
	init_pd();
	init_fpt();
	init_fbpt(mb_ptr);
	__builtin_printf("Pd: 0x%08X, Kpt: 0x%08X, FBpt: 0x%08X\n", (unsigned) kernel_directory, (unsigned) kernel_page_table, (unsigned) fb_page_table);
	install_service_routine(14, page_fault_handler);
	pd_load(kernel_directory);
	paging_enable();
#ifdef MAP_FB_TO_4MB
	fb_set(0x400000);
#endif
}
