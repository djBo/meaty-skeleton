#include <kernel/kernel.h>
#include <arch/i386/mm.h>

#include <stdlib.h>
#include <stddef.h>

// I'm keeping it simple for now, and just state there is no more than 4G of RAM :P
// Also, there's no free... so there's that...
// Last but not least, I still identity map the first 4Mb!!!!!

static uint32_t phys_start;
static uint32_t phys_end;
static uint32_t phys_blocks;

static uint32_t page_next;
static uint32_t pages;

#define align_up(num, align) (((num) + ((align) - 1)) & ~((align) - 1))

// Get the address of the next available physical 4k page in RAM
uint32_t page_get() {
	uint32_t ret = page_next;
	page_next = align_up(page_next+1, 0x1000);
	pages--;
	return ret;
}

void init_mm(multiboot_info_t *mb_ptr) {
	if (CHECK_FLAG(mb_ptr->flags, MULTIBOOT_INFO_MEM_MAP)) {
		__builtin_printf("[mem] initialize memory map\n");

		// Start with reading multiboot and fetching the main memory region (We'll get to LOW-MEM later)

		multiboot_memory_map_t *mmap;
		for (mmap = (multiboot_memory_map_t*) mb_ptr->mmap_addr;
				(unsigned long) mmap < mb_ptr->mmap_addr + mb_ptr->mmap_length;
				mmap = (multiboot_memory_map_t*) ((unsigned long) mmap + mmap->size + sizeof(mmap->size))) {
			if (mmap->addr > 0 && mmap->type == 1) {
				phys_start = (unsigned) (mmap->addr & 0xffffffff);
				phys_end = phys_start + (unsigned) (mmap->len & 0xffffffff);
				phys_blocks = (unsigned) (mmap->len & 0xffffffff) / 0x1000;
				__builtin_printf("Start: 0x%08X, blocks: %u\n", phys_start, phys_blocks);
				break;
			}
		}

		// Now check where the last module ends
		// NB there should be a better way to get the information of the "last" module in the list
		// than walking the list
		if (CHECK_FLAG(mb_ptr->flags, MULTIBOOT_INFO_MODS) && mb_ptr->mods_count > 0) {

			multiboot_module_t *mod;
			unsigned int i;
			for (i = 0, mod = (multiboot_module_t*) mb_ptr->mods_addr; i < mb_ptr->mods_count; i++, mod++) {
				if (i == mb_ptr->mods_count - 1) {
					page_next = align_up(mod->mod_end, 0x1000);
					pages = (phys_end - page_next) / 4096;
					__builtin_printf("Page: 0x%08X, count: %u\n", page_next, pages);
					__builtin_printf("Next: 0x%08X\n", align_up(page_next+1, 0x1000));
					break;
				}
			}
		}

	} else {
		__builtin_printf("No memory map!\n");
		abort();
	}
}

/*
#define PAGE_SIZE 4096U
#define PAGE_SHIFT 12U

static paddr_t phys_base = 0;
static paddr_t phys_limit = 0;
static uint32_t total_pages = 0;

// bitmap: 1 => used, 0 => free
static uint8_t *page_bitmap = NULL;
static uint32_t bitmap_bytes = 0;

// simple hint to speed allocation
static uint32_t last_search = 0;

static inline void bitmap_set(uint32_t page_idx)   { page_bitmap[page_idx >> 3] |= (1 << (page_idx & 7)); }
static inline void bitmap_clear(uint32_t page_idx) { page_bitmap[page_idx >> 3] &= ~(1 << (page_idx & 7)); }
static inline int  bitmap_test(uint32_t page_idx)  { return (page_bitmap[page_idx >> 3] >> (page_idx & 7)) & 1; }

void pmm_init(paddr_t start, paddr_t end) {
    phys_base = start;
    phys_limit = end;
    total_pages = (phys_limit - phys_base) / PAGE_SIZE;
    bitmap_bytes = (total_pages + 7) / 8;

    // For now allocate the bitmap at the first free page after kernel/modules.
    // Caller should reserve the area used for the bitmap with pmm_reserve_range.
    // We'll zero the bitmap now; caller must call pmm_reserve_range(phys_for_bitmap, bitmap_bytes)
    page_bitmap = (uint8_t*)phys_to_virt(phys_base); // temporary assumption: identity mapping of low mem
    memset(page_bitmap, 0, bitmap_bytes);
    last_search = 0;
}

// mark range used (used to reserve kernel, modules, bitmap, other devices)
void pmm_reserve_range(paddr_t start, paddr_t len) {
    paddr_t a = (start - phys_base) / PAGE_SIZE;
    paddr_t cnt = ( (len + PAGE_SIZE - 1) / PAGE_SIZE );
    for (uint32_t i = 0; i < cnt; ++i) bitmap_set((uint32_t)(a + i));
}

paddr_t pmm_alloc_page(void) {
    for (uint32_t i = last_search; i < total_pages; ++i) {
        if (!bitmap_test(i)) {
            bitmap_set(i);
            last_search = i + 1;
            return phys_base + (i * PAGE_SIZE);
        }
    }
    for (uint32_t i = 0; i < last_search; ++i) {
        if (!bitmap_test(i)) {
            bitmap_set(i);
            last_search = i + 1;
            return phys_base + (i * PAGE_SIZE);
        }
    }
    return 0; // OOM
}

void pmm_free_page(paddr_t p) {
    if (p < phys_base || p >= phys_limit) return;
    uint32_t idx = (p - phys_base) / PAGE_SIZE;
    bitmap_clear(idx);
    if (idx < last_search) last_search = idx;
}

// very small helpers; adjust if you later relocate kernel to higher-half
void *phys_to_virt(paddr_t p) {
    return (void*)(uintptr_t)p; // identity: fine while low-memory identity mapping exists
}

paddr_t virt_to_phys(void *v) {
    return (paddr_t)(uintptr_t)v;
}

// Top-level init which consumes multiboot info. Call this early (before init_paging)
void init_mm(multiboot_info_t *mb_ptr) {
    // find first usable region (like your code did) but keep entire region range
    if (!CHECK_FLAG(mb_ptr->flags, MULTIBOOT_INFO_MEM_MAP)) {
        __builtin_printf("No memory map!\n");
        abort();
    }

    multiboot_memory_map_t *mmap;
    paddr_t first_start = 0, first_end = 0;
    for (mmap = (multiboot_memory_map_t*) mb_ptr->mmap_addr;
            (uintptr_t)mmap < mb_ptr->mmap_addr + mb_ptr->mmap_length;
            mmap = (multiboot_memory_map_t*) ((uintptr_t) mmap + mmap->size + sizeof(mmap->size))) {
        if (mmap->type == 1) { // available
            first_start = (paddr_t)(mmap->addr & 0xFFFFFFFF);
            first_end = first_start + (paddr_t)(mmap->len & 0xFFFFFFFF);
            break;
        }
    }
    if (!first_start) abort();

    pmm_init(first_start, first_end);

    // Reserve low pages used by boot modules and kernel image
    if (CHECK_FLAG(mb_ptr->flags, MULTIBOOT_INFO_MODS) && mb_ptr->mods_count > 0) {
        // reserve up to last module end (like your code)
        multiboot_module_t *mod = (multiboot_module_t*) mb_ptr->mods_addr;
        multiboot_module_t *last = &mod[mb_ptr->mods_count - 1];
        paddr_t after_mod = (paddr_t) ((last->mod_end + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1));
        pmm_reserve_range(first_start, after_mod - first_start);
        __builtin_printf("[mem] reserved kernel+mods up to 0x%08X\n", (unsigned)after_mod);
    }
}
*/
