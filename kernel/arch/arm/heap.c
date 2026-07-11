#include <kernel/heap.h>
#include <stdint.h>
#include <stddef.h>

#include <string.h>

// static void heap_init(uint32_t heap_start);
/**
 * implement kmalloc as a linked list of allocated segments.
 * Segments should be 4 byte aligned.
 * Use best fit algorithm to find an allocation
 */

heap_segment_t * heap_segment_list_head;

void heap_init(uint32_t heap_start) {
	heap_segment_list_head = (heap_segment_t *) heap_start;
	bzero(heap_segment_list_head, sizeof(heap_segment_t));
	heap_segment_list_head->segment_size = KERNEL_HEAP_SIZE;
}
