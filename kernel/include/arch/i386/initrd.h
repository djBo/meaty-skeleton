#ifndef KERNEL_INITRD_H
#define KERNEL_INITRD_H

#include <stdint.h>
#include "vfs.h"

struct initrd_header_struct {
	uint32_t nfiles;
};
typedef struct initrd_header_struct initrd_header_t;

struct initrd_file_struct {
	uint8_t magic;
	char name[64];
	uint32_t offset;
	uint32_t length;
};
typedef struct initrd_file_struct initrd_file_t;

vfs_node_t *init_initrd(uint32_t location);

#endif /* KERNEL_INITRD_H */
