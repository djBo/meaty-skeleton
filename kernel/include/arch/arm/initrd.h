#ifndef _KERNEL_INITRD_H
#define _KERNEL_INITRD_H

#include <stdint.h>
#include <arch/arm/atag.h>

typedef struct {
	uint32_t addr;
	uint32_t size;
} initrd_t;

void initrd_init(atag_t *atags);

#endif /* _KERNEL_INITRD_H */
