#include <kernel/fb.h>
#include <kernel/kernel.h>
#include <arch/i386/multiboot.h>
#include <arch/i386/timer.h>

#include <string.h>

#include "vga.h"

fb_t fb = { .fb_con = 1 };
fbcon_t fbcon = { .fg_color = 0xFFFFFF };

void fb_flip(void) {
    // Grub does not supply us with a double buffered framebuffer
}

void fb_init(void *ctx) {
    multiboot_info_t *mb_ptr = (multiboot_info_t *) ctx;
    if (CHECK_FLAG(mb_ptr->flags, MULTIBOOT_INFO_FRAMEBUFFER_INFO)) {
        fb.fb_addr = (unsigned char *)(uintptr_t)mb_ptr->framebuffer_addr;
        fb.fb_pitch = mb_ptr->framebuffer_pitch;
        fb.fb_width = mb_ptr->framebuffer_width;
        fb.fb_height = mb_ptr->framebuffer_height;
        fb.fb_bpp = mb_ptr->framebuffer_bpp;
        fb.fb_type = mb_ptr->framebuffer_type;

        fb_color(colors[VGA_COLOR_LIGHT_GREY], colors[VGA_COLOR_BLACK]);

        fb.fb_size = fb.fb_width * fb.fb_height * (fb.fb_bpp / 8);
        fbcon.max_x = fb.fb_width / font_width();
        fbcon.max_y = fb.fb_height / font_height();
        timer_func = fb_cursor;
    }
}
