#include <arch/arm/atag.h>

#define MAGIC_NR (448 * 1024 * 1024)
#define ATAGS_ADDR ((atag_t *)0x100)

void debug_tags(atag_t * atags) {
    __builtin_printf("[atag] Traverse start: 0x%08X\r\n", (unsigned int) atags);
    while (atags->hdr.tag != ATAG_NONE) {
        switch(atags->hdr.tag) {
            case ATAG_CORE:
                __builtin_printf("[atag] Core flags: 0x%08X, page size: 0x%08X, rootdev: 0x%08X\r\n", (unsigned int) atags->core.flags, (unsigned int) atags->core.pagesize, (unsigned int) atags->core.rootdev);
                break;
            case ATAG_MEM:
                __builtin_printf("[atag] Memory size: %d, start: 0x%08X\r\n", (int) atags->mem.size, (unsigned int) atags->mem.start);
                break;
            case ATAG_VIDEOTEXT:
                __builtin_printf("[atag] Text size: %dx%d, page: 0x%04X, mode: %d, cols: %d, lines: %d, ega: %d, vga: %d, points: %d\r\n", atags->videotext.x, atags->videotext.y, atags->videotext.video_page, atags->videotext.video_mode, atags->videotext.video_cols, atags->videotext.video_lines, atags->videotext.video_ega_bx, atags->videotext.video_isvga, atags->videotext.video_points);
                break;
            case ATAG_RAMDISK:
                __builtin_printf("[atag] Ramdisk flags: 0x%08X, size: 0x%08X, start: 0x%08X\r\n", (unsigned int) atags->ramdisk.flags, (unsigned int) atags->ramdisk.size, (unsigned int) atags->ramdisk.start);
                break;
            case ATAG_INITRD2:
                __builtin_printf("[atag] Initrd size: %d, start: 0x%08X\r\n", (int) atags->initrd2.size, (unsigned int) atags->initrd2.start);
                break;
            case ATAG_SERIAL:
                __builtin_printf("[atag] Serial 0x%08X%08X\r\n", (unsigned int) atags->serialnr.high, (unsigned int) atags->serialnr.low);
                break;
            case ATAG_REVISION:
                __builtin_printf("[atag] Revision 0x%08X\r\n", (unsigned int) atags->revision.rev);
                break;
            case ATAG_VIDEOLFB:
                __builtin_printf("[atag] Video width: %d, height: %d, depth: %d\r\n", atags->videolfb.lfb_width, atags->videolfb.lfb_height, atags->videolfb.lfb_depth);
                break;
            case ATAG_CMDLINE:
                __builtin_printf("[atag] Command line: %s\r\n", atags->cmdline.cmdline);
                break;
        }
        atags = tag_next(atags);
   }
    __builtin_printf("[atag] Traverse end\r\n");
}

uint32_t get_mem_size(atag_t * atags) {
   while (atags->hdr.tag != ATAG_NONE) {
       if (atags->hdr.tag == ATAG_MEM) {
           __builtin_printf("[mem] %d\r\n", (int) atags->mem.size);
           return atags->mem.size;
       }
       atags = tag_next(atags);
   }
   __builtin_printf("[mem] Magic number: %d!\r\n", MAGIC_NR);
   return MAGIC_NR; // Magic number for RPI0? :D
}

void atag_init(atag_t * atag) {
    if (atag != ATAGS_ADDR) return;
}
