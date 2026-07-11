#ifndef KERNEL_MM_H
#define KERNEL_MM_H

#include <stdint.h>
#include <arch/i386/multiboot.h>

uint32_t page_get();

void init_mm(multiboot_info_t *mb_ptr);

//typedef uint32_t paddr_t;

//// Physical page manager
//void pmm_init(paddr_t phys_start, paddr_t phys_end);
//paddr_t pmm_alloc_page(void);      // returns physical address of 4KiB page or 0
//void pmm_free_page(paddr_t p);
//void pmm_reserve_range(paddr_t start, paddr_t len);

//// helpers
//void *phys_to_virt(paddr_t p);
//paddr_t virt_to_phys(void *v);

#endif /* KERNEL_MM_H */
