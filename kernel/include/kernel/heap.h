#ifndef KERNEL_HEAP_H
#define KERNEL_HEAP_H

#include <stdint.h>
#include <stddef.h>
#include <kernel/list.h>

#define KERNEL_HEAP_SIZE (1024*1024)

typedef struct heap_segment{
    struct heap_segment * next;
    struct heap_segment * prev;
    uint32_t is_allocated;
    uint32_t segment_size;  // Includes this header
} heap_segment_t;

extern heap_segment_t * heap_segment_list_head;

void heap_init(uint32_t heap_start);

#endif /* KERNEL_HEAP_H */
