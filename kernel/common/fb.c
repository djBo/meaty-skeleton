#include <kernel/fb.h>

static inline void fb_put(unsigned int idx, unsigned char r, unsigned char g, unsigned char b) {
    if (fb.fb_addr) {
        fb.fb_addr[idx] = r;
        fb.fb_addr[idx + 1] = g;
        fb.fb_addr[idx + 2] = b;
    }
}

void fb_char(unsigned char c, unsigned int x, unsigned int y, unsigned int fgcolor, unsigned int bgcolor) {
    unsigned char *glyph = font_glyph(c);

    for (int cy = 0; cy < font_height(); cy++) {
        for (int cx = 0; cx < font_width(); cx++) {
            if (glyph[cy] & font_mask[cx]) {
                fb_plot(x + cx, y + cy, fgcolor);
            } else {
                fb_plot(x + cx, y + cy, bgcolor);
            }
        }
    }
}

void fb_clear(void) {
    fbcon.cursor = 0;
    fbcon.chr_x = 0;
    fbcon.chr_y = 0;
    if (fb.fb_addr)
        memset((void*) (uint32_t) fb.fb_addr, 0, fb.fb_width * fb.fb_height * (fb.fb_bpp / 8));
}

void fb_color(uint32_t foreground, uint32_t background) {
    fbcon.fg_color = foreground;
    fbcon.bg_color = background;
}

void fb_con(uint8_t enabled) {
    fb.fb_con = enabled;
}

void fb_cursor(void) {
    if (fbcon.cursor == 1) {
        fbcon.cursor = 0;
        fb_char(' ', fbcon.chr_x, fbcon.chr_y, fbcon.fg_color, fbcon.bg_color);
    } else {
        fbcon.cursor = 1;
        fb_char(128, fbcon.chr_x, fbcon.chr_y, fbcon.fg_color, fbcon.bg_color);
    }
}

void fb_plot(unsigned int x, unsigned int y, unsigned int color) {
	// Ensure we remain in the boundaries of our pixel space to avoid Page Fault exceptions.
	if (x < fb.fb_width && y < fb.fb_height) {
		unsigned int idx = x * (fb.fb_bpp / 8) + y * fb.fb_pitch;
		unsigned char r = (color >> 16) & 255;
		unsigned char g = (color >> 8) & 255;
		unsigned char b = color & 255;
		fb_put(idx, r, g, b);
	}
}

void fb_putchar(uint8_t c) {
    if (!fb.fb_con) return;
    if (c >= ' ' && c < 128) {
        fb_char(c, fbcon.chr_x, fbcon.chr_y, fbcon.fg_color, fbcon.bg_color);
        fbcon.chr_x += font_width();
    } else {
        switch (c) {
        case 0x08:
            if (fbcon.cursor == 1) {
                fb_char(' ', fbcon.chr_x, fbcon.chr_y, fbcon.fg_color, fbcon.bg_color);
            }
            if (fbcon.chr_x > 0) {
                fbcon.chr_x -= font_width();
                fb_char(' ', fbcon.chr_x, fbcon.chr_y, fbcon.fg_color, fbcon.bg_color);
            }
            if (fbcon.cursor == 1) {
                fb_char(128, fbcon.chr_x, fbcon.chr_y, fbcon.fg_color, fbcon.bg_color);
            }
            break;
        case 0x09:
            // Increment 8
            break;
        case '\r':
            fbcon.chr_x = 0;
            break;
        case '\n':
            if (fbcon.cursor == 1) {
                fb_char(' ', fbcon.chr_x, fbcon.chr_y, fbcon.fg_color, fbcon.bg_color);
            }
            fbcon.chr_x = 0;
            fbcon.chr_y += font_height();
            if (fbcon.cursor == 1) {
                fb_char(128, fbcon.chr_x, fbcon.chr_y, fbcon.fg_color, fbcon.bg_color);
            }
        }
    }

    // Did we reach the end of the line?
    if (fbcon.chr_x >= (fbcon.max_x * font_width())) {
        fbcon.chr_x = 0;
        fbcon.chr_y += font_height();
    }

    // Do we need to scroll?
    if (fbcon.chr_y >= fb.fb_height) {
        fb_vscroll(font_height());
        fbcon.chr_x = 0;
        fbcon.chr_y = fb.fb_height - font_height();
    }
}

void fb_rainbow(void) {
    uint8_t *buf = (uint8_t *)fb.fb_addr;
    uint32_t w  = fb.fb_width;
    uint32_t h  = fb.fb_height;
    uint32_t pitch = fb.fb_pitch;
    uint32_t bpp = fb.fb_bpp;

    //fb_flip();

    for (uint32_t y = 0; y < h; y++) {
        float v = (h > 1) ? (float)y / (float)(h - 1) : 0.0f; // 0.0 at top, 1.0 at bottom
        uint8_t *row = buf + y * pitch;
        for (uint32_t x = 0; x < w; x++) {
            float u = (w > 1) ? (float)x / (float)(w - 1) : 0.0f; // 0.0 at left, 1.0 at right

            uint8_t r = (uint8_t)((1.0f - v) * 255.0f + 0.5f);
            uint8_t g = (uint8_t)(u * 255.0f + 0.5f);
            uint8_t b = (uint8_t)(v * 255.0f + 0.5f);

            if (bpp == 32)
                ((uint32_t *)row)[x] = ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
            else if (bpp == 24) {
                row[x * 3 + 0] = r;
                row[x * 3 + 1] = g;
                row[x * 3 + 2] = b;
            }
        }
    }

    //fb_flip();

    //size_t len = w * h * (bpp / 8);
    //memmove(fb.fb_addr + len, fb.fb_addr, len);
}

void fb_rect(unsigned int x, unsigned int y, unsigned int w, unsigned int h, unsigned int color) {
	// Ensure we remain in the boundaries of our pixel space to avoid Page Fault exceptions.
	if (x >= fb.fb_width || x + w >= fb.fb_width) {
		w = fb.fb_width - x;
	}
	if (y >= fb.fb_height || y + h >= fb.fb_height) {
		h = fb.fb_height - y;
	}

#ifndef FB_FAST_RECT
	unsigned int bpp = fb.fb_bpp / 8;
	unsigned int idx = x * bpp + y * fb.fb_pitch;
	unsigned char r = (color >> 16) & 255;
	unsigned char g = (color >> 8) & 255;
	unsigned char b = color & 255;

	for (unsigned int j = 0; j < h; j++) {
		for (unsigned int i = 0; i < w; i++) {
			fb_put(idx + i * bpp, r, g, b);
		}
		idx += fb.fb_pitch;
	}
#else
    uint32_t *restrict buf = (uint32_t *)fb.fb_addr;
    uint32_t stride = fb.fb_pitch >> 2;
    uint32_t *row = buf + y * stride + x;
    for (unsigned yy = 0; yy < h; yy++) {
        uint32_t *restrict p = row;
        for (unsigned xx = 0; xx < w; xx++)
            *p++ = color;
        row += stride;
    }
    //for (unsigned yy = 0; yy < h; yy++) {
    //    uint32_t *restrict p = row;
    //    unsigned n = w;
    //    while (n--)
    //        *p++ = color;
    //    row += stride;
    //}
#endif
}

void fb_set(uint64_t addr) {
    fb.fb_addr = (unsigned char *)(uintptr_t)addr;
}

void fb_vscroll(uint8_t y) {
    uint32_t offset_top = y * fb.fb_pitch;
    uint32_t offset_bottom = (fb.fb_height - y) * fb.fb_pitch;
    memmove((void*) (uint32_t) fb.fb_addr, (void*) (uint32_t) fb.fb_addr + offset_top, offset_bottom);
    memset((void*) (uint32_t) fb.fb_addr + offset_bottom, 0, offset_top);
}
