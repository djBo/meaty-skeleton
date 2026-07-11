#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#include <kernel/fb.h>
#include <kernel/font.h>
//#include <kernel/mm.h>
//#include <kernel/mmio.h>
//#include <kernel/timer.h>

#include <6502/vdg6502.h>

static uint8_t vram[VDG_SIZE] __attribute__((aligned(1)));
static bool drawn = false;

static uint32_t vdg_char_x = 0;
static uint32_t vdg_char_y = 0;

void vdg6502_init(void) {
    bzero(vram, VDG_SIZE);
}

inline uint8_t vdg6502_read(uint16_t addr) {
    if (addr < VDG_SIZE) return vram[addr];
    return 0;
}

inline void vdg6502_write(uint16_t addr, uint8_t val) {
    if (addr < VDG_SIZE) {
        vram[addr] = val;
        drawn = false;
    }
}

void vdg6502_draw(void) {
    if (drawn) return;

    extern uint32_t fb_width;
    extern uint32_t fb_height;

    int x_off = (fb_width - (VDG_WIDTH * VDG_PPP)) / 2;
    int y_off = (fb_height - (VDG_HEIGHT * VDG_PPP)) / 2;

    int idx = 0;
    int y = 0;
    while (y < VDG_HEIGHT) {
        int x = 0;
        while (x < VDG_WIDTH) {
            uint8_t pixels = vram[idx];
            for (int i = 0; i < 8; i++) {
                int fb_x = ((x + i) * VDG_PPP) + x_off;
                int fb_y = (y * VDG_PPP) + y_off;
                fb_rect(fb_x, fb_y, VDG_PPP, VDG_PPP, pixels & 1<<(7-i) ? COLOR_WHITE : COLOR_BLACK);
            }
            x+=8;
            idx++;
        }
        y++;
    }
    drawn = true;
}

static void vdg6502_set(uint32_t x, uint32_t y, bool enabled) {
    uint32_t idx = (y << 5) + (x >> 3);
    uint8_t mask = 0x80 >> (x & 7);
    if (enabled)
        vram[idx] |= mask;
    else
        vram[idx] &= ~mask;
}

static void vdg6502_char(uint8_t c, uint32_t x, uint32_t y) {
    unsigned char *glyph = font_glyph(c);
    for (int cy = 0; cy < font_height(); cy++) {
        for (int cx = 0; cx < font_width(); cx++) {
            if (glyph[cy] & font_mask[cx]) {
                vdg6502_set(x + cx, y + cy, true);
            } else {
                vdg6502_set(x + cx, y + cy, false);
            }
        }
    }

}

static void vdg6502_vscroll(uint8_t y) {
    uint32_t offset_t = y * (VDG_WIDTH / 8);
    uint32_t offset_b = (VDG_HEIGHT - y) * (VDG_WIDTH / 8);
	memmove((void*) (uint32_t) vram, (void*) (uint32_t) vram + offset_t, offset_b);
	memset((void*) (uint32_t) vram + offset_b, 0, offset_t);
}

void vdg6502_putch(uint8_t c) {
    if (c >= ' ' && c < 128) {
        vdg6502_char(c, vdg_char_x, vdg_char_y);
        vdg_char_x += font_width();
    } else {
        switch (c) {
            case '\n':
                vdg_char_x = 0;
                vdg_char_y += font_height();
                break;
            default:
                printf("%02X\r\n", c);
        }
    }
    if (vdg_char_x > ((uint32_t)VDG_WIDTH - (uint32_t)font_width())) {
        vdg_char_x = 0;
        vdg_char_y += font_height();
    }
    if (vdg_char_y >= VDG_HEIGHT) {
        vdg6502_vscroll(font_height());
        vdg_char_x = 0;
        vdg_char_y = VDG_HEIGHT - font_height();
    }
    drawn = false;
}
