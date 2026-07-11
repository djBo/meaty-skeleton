
#include <arch/arm/initrd.h>

initrd_t initrd;

void initrd_init(atag_t *atags) {
   while (atags->hdr.tag != ATAG_NONE) {
       if (atags->hdr.tag == ATAG_INITRD2) {
           __builtin_printf("[initrd] %d\r\n", (int) atags->initrd2.size);
           initrd.addr = atags->initrd2.start;
           initrd.size = atags->initrd2.size;
       }
       atags = tag_next(atags);
   }
}
