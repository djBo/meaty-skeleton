#include <kernel/fb.h>
#include <kernel/font.h>
#include <arch/arm/mbox.h>
#include <arch/arm/timer.h>

#define FB_FAST_RECT

#ifdef USE_PROP
#include <arch/arm/tag.h>
#endif
#include <stdio.h>
#include <string.h>

#define FB_MEMORY_OFFSET 0x40000000
#ifndef PREFERRED_WIDTH
    #define PREFERRED_WIDTH 800
#endif
#ifndef PREFERRED_HEIGHT
    #define PREFERRED_HEIGHT 600
#endif
#define PREFERRED_DEPTH 32

unsigned char *fb_addr;
uint32_t fb_pitch;
uint32_t fb_width;
uint32_t fb_height;
uint8_t fb_bpp;
uint8_t fb_type;
uint32_t fb_size;
bool bf_con = false;
bool flipped = false;

static uint32_t bg_color = 0;
static uint32_t fg_color = 0xFFFFFF;

uint32_t chr_x = 0, chr_y = 0;
uint32_t max_x = 0, max_y = 0;
uint8_t cursor = 0;

#ifndef USE_PROP
typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t vwidth;
    uint32_t vheight;
    uint32_t pitch;
    uint32_t depth;
    uint32_t x_offset;
    uint32_t y_offset;
    void * pointer;
    uint32_t size;
} fb_init_t;

fb_init_t __attribute__((aligned(16))) fbinit;
#endif

static void fb_put(unsigned int idx, unsigned char r, unsigned char g, unsigned char b) {
    if (fb_addr) {
        fb_addr[idx] = r;
        fb_addr[idx + 1] = g;
        fb_addr[idx + 2] = b;
    }
}

void fb_plot(unsigned int x, unsigned int y, unsigned int color) {
    // Ensure we remain in the boundaries of our pixel space to avoid Page Fault exceptions.
    if (x < fb_width && y < fb_height) {
        unsigned int idx = x * (fb_bpp / 8) + y * fb_pitch;
        unsigned char r = (color >> 16) & 0xFF;
        unsigned char g = (color >> 8) & 0xFF;
        unsigned char b = color & 0xFF;
        fb_put(idx, r, g, b);
    }
}

void fb_rect(unsigned int x, unsigned int y, unsigned int w, unsigned int h, unsigned int color) {
	// Ensure we remain in the boundaries of our pixel space to avoid Page Fault exceptions.
	if (x >= fb_width || x + w >= fb_width) {
		w = fb_width - x;
	}
	if (y >= fb_height || y + h >= fb_height) {
		h = fb_height - y;
	}

#ifndef FB_FAST_RECT
	unsigned int bpp = fb_bpp / 8;
	unsigned int idx = x * bpp + y * fb_pitch;
	unsigned char r = (color >> 16) & 255;
	unsigned char g = (color >> 8) & 255;
	unsigned char b = color & 255;

	for (unsigned int j = 0; j < h; j++) {
		for (unsigned int i = 0; i < w; i++) {
			fb_put(idx + i * bpp, r, g, b);
		}
		idx += fb_pitch;
	}
#else
    uint32_t *restrict fb = (uint32_t *)fb_addr;
    uint32_t stride = fb_pitch >> 2;
    uint32_t *row = fb + y * stride + x;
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

void fb_putch(uint8_t c) {
    if (!bf_con) return;
	if (c >= ' ' && c < 128) {
		fb_char(c, chr_x, chr_y, fg_color, bg_color);
		chr_x += font_width();
	} else {
		switch (c) {
		case 0x08:
			if (cursor == 1) {
				fb_char(' ', chr_x, chr_y, fg_color, bg_color);
			}
			if (chr_x > 0) {
				chr_x -= font_width();
				fb_char(' ', chr_x, chr_y, fg_color, bg_color);
			}
			if (cursor == 1) {
				fb_char(128, chr_x, chr_y, fg_color, bg_color);
			}
			break;
		case 0x09:
			// Increment 8
			break;
		case '\r':
			chr_x = 0;
			break;
		case '\n':
			if (cursor == 1) {
				fb_char(' ', chr_x, chr_y, fg_color, bg_color);
			}
			chr_x = 0;
			chr_y += font_height();
			if (cursor == 1) {
				fb_char(128, chr_x, chr_y, fg_color, bg_color);
			}
		}
	}

	// Did we reach the end of the line?
	if (chr_x >= (max_x * font_width())) {
		chr_x = 0;
		chr_y += font_height();
	}

	// Do we need to scroll?
	if (chr_y >= fb_height) {
		fb_vscroll(font_height());
		chr_x = 0;
		chr_y = fb_height - font_height();
	}

}

void fb_clear(void) {
    cursor = 0;
    chr_x = 0;
    chr_y = 0;
    memset((void*) (uint32_t) fb_addr, 0, fb_width * fb_height * (fb_bpp / 8));
}

void fb_cursor(void) {
	if (cursor == 1) {
		cursor = 0;
		fb_char(' ', chr_x, chr_y, fg_color, bg_color);
	} else {
		cursor = 1;
		fb_char(128, chr_x, chr_y, fg_color, bg_color);
	}
}

void fb_color(uint32_t foreground, uint32_t background) {
	fg_color = foreground;
	bg_color = background;
}

void fb_vscroll(uint8_t y) {
	uint32_t offset_top = y * fb_pitch;
	uint32_t offset_bottom = (fb_height - y) * fb_pitch;
	memmove((void*) (uint32_t) fb_addr, (void*) (uint32_t) fb_addr + offset_top, offset_bottom);
	memset((void*) (uint32_t) fb_addr + offset_bottom, 0, offset_top);
}

void fb_con(bool enabled) {
    bf_con = enabled;
}

void fb_flip(void) {
#ifndef USE_PROP
#else
    flipped = !flipped;
    bzero((void *) mbox, sizeof(mbox));
    mbox[0] = 8 * 4;
    mbox[1] = MBOX_REQUEST;
    mbox[2] = TAG_FB_SET_VIRTUAL_OFFSET;
    mbox[3] = 8;
    mbox[4] = 8;
    mbox[5] = 0;
    mbox[6] = flipped ? fb_height : 0;
    mbox[7] = TAG_LAST;

    delay(150);
    if (mbox_call(MBOX_CH_PROP)) {
        //printf("Everything went okay it seems?\r\n");
    }
    delay(150);
#endif
}

void fb_init(void *ctx) {
    (void) ctx;
    delay(150);
#ifndef USE_PROP
    mail_message_t msg;
    bzero(&fbinit, sizeof(fb_init_t));
    fbinit.width = PREFERRED_WIDTH;
    fbinit.height = PREFERRED_HEIGHT;
    fbinit.vwidth = fbinit.width;
    fbinit.vheight = fbinit.height * 2;
    fbinit.depth = PREFERRED_DEPTH;

    msg.data = ((uint32_t)&fbinit + FB_MEMORY_OFFSET) >> 4;
    mailbox_send(msg, MBOX_CH_FB);
    msg = mailbox_read(MBOX_CH_FB);
    // __builtin_printf("[fb] %08X\r\n", msg.data);

    if (msg.data != 0) {
        __builtin_printf("[fb] Unable to initialize desired screen resolution to %dx%dx%d\r\n", PREFERRED_WIDTH, PREFERRED_HEIGHT, PREFERRED_DEPTH);
    }

    fb_width = fbinit.width;          //get actual physical width
    fb_height = fbinit.height;         //get actual physical height
    fb_bpp = fbinit.depth;         //get number of bits per pixel
    fb_pitch = fbinit.pitch;         //get number of bytes per line
    fb_type = 1;         //get the actual channel order
    delay(150);
    fb_size = fbinit.size;
    chr_x = 0;
    chr_y = 0;
    max_x = fb_width / font_width();
    max_y = fb_height / font_height();
    __builtin_printf("[fb] %dx%d (%dx%d) @ %d (%d) 0x%08X / %d (%d)\r\n", (int) fb_width, (int) fb_height, (int) fbinit.vwidth, (int) fbinit.vheight, fb_bpp, fb_type, (unsigned int) fbinit.pointer - FB_MEMORY_OFFSET, (int) fb_size, (int) fb_pitch);
    delay(150);
    fb_addr = (unsigned char*) (uint32_t) fbinit.pointer - FB_MEMORY_OFFSET;
    chr_x = 0;
    chr_y = 0;
    cursor = 0;
#else
    bzero((void *) mbox, sizeof(mbox));
    mbox[0] = 35*4;
    mbox[1] = MBOX_REQUEST;

    mbox[2] = TAG_FB_SET_DISPLAY_DIMENSION;  //set phy wh
    mbox[3] = 8;
    mbox[4] = 8;
    mbox[5] = PREFERRED_WIDTH;         //FrameBufferInfo.width
    mbox[6] = PREFERRED_HEIGHT;          //FrameBufferInfo.height

    mbox[7] = TAG_FB_SET_VIRTUAL_DIMENSION;  //set virt wh
    mbox[8] = 8;
    mbox[9] = 8;
    mbox[10] = PREFERRED_WIDTH;        //FrameBufferInfo.virtual_width
    mbox[11] = PREFERRED_HEIGHT * 2;         //FrameBufferInfo.virtual_height

    mbox[12] = TAG_FB_SET_VIRTUAL_OFFSET; //set virt offset
    mbox[13] = 8;
    mbox[14] = 8;
    mbox[15] = 0;           //FrameBufferInfo.x_offset
    mbox[16] = 0;           //FrameBufferInfo.y.offset

    mbox[17] = TAG_FB_SET_DEPTH; //set depth
    mbox[18] = 4;
    mbox[19] = 4;
    mbox[20] = PREFERRED_DEPTH;          //FrameBufferInfo.depth

    mbox[21] = TAG_FB_SET_PIXEL_ORDER; //set pixel order
    mbox[22] = 4;
    mbox[23] = 4;
    mbox[24] = 1;           //RGB, not BGR preferably

    mbox[25] = TAG_FB_ALLOC; //get framebuffer, gets alignment on request
    mbox[26] = 8;
    mbox[27] = 8;
    mbox[28] = 0;        //FrameBufferInfo.pointer
    mbox[29] = 0;           //FrameBufferInfo.size

    mbox[30] = TAG_FB_GET_PITCH; //get pitch
    mbox[31] = 4;
    mbox[32] = 4;
    mbox[33] = 0;           //FrameBufferInfo.pitch

    mbox[34] = TAG_LAST;

    delay(150);

    //this might not return exactly what we asked for, could be
    //the closest supported resolution instead
    if (mbox_call(MBOX_CH_PROP) && mbox[20] == 32 && mbox[28] != 0) {
        mbox[28] &= 0x3FFFFFFF;   //convert GPU address to ARM address
        fb_width = mbox[5];          //get actual physical width
        fb_height = mbox[6];         //get actual physical height
        fb_bpp = mbox[20];         //get number of bits per pixel
        fb_pitch = mbox[33];         //get number of bytes per line
        fb_type = mbox[24];         //get the actual channel order
        fb_size = mbox[29];
        chr_x = 0;
        chr_y = 0;
        max_x = fb_width / font_width();
        max_y = fb_height / font_height();
        __builtin_printf("[fb] %dx%d (%dx%d) @ %d (%d) 0x%08X / %d (%d)\r\n", (int) fb_width, (int) fb_height, mbox[10], mbox[11], fb_bpp, fb_type, (unsigned int) mbox[28], (int) fb_size, (int) fb_pitch);
        fb_addr = (void*)((unsigned long)mbox[28]);
        chr_x = 0;
        chr_y = 0;
        cursor = 0;
    } else {
        __builtin_printf("Unable to initialize desired screen resolution to %dx%dx%d\r\n", PREFERRED_WIDTH, PREFERRED_HEIGHT, PREFERRED_DEPTH);
    }
#endif
    //usleep(1000000);
    //delay(10000000);
    //fb_clear();
    //fb_plot(10, 10, COLOR_RED);
    //fb_plot(20, 20, COLOR_GREEN);
    //fb_plot(30, 30, COLOR_BLUE);
    //fb_char('A', 40, 40, COLOR_WHITE, COLOR_BLACK);
    //usleep(5000000);
    //delay(50000000);
    //fb_clear();
}

void fb_rainbow(void) {
    uint8_t *fb = (uint8_t *)fb_addr;
    uint32_t w  = fb_width;
    uint32_t h  = fb_height;
    uint32_t pitch = fb_pitch;
    uint32_t bpp = fb_bpp;

    fb_flip();

    for (uint32_t y = 0; y < h; y++) {
        float v = (h > 1) ? (float)y / (float)(h - 1) : 0.0f; // 0.0 at top, 1.0 at bottom
        uint8_t *row = fb + y * pitch;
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

    fb_flip();

    size_t len = w * h * (bpp / 8);
    memmove(fb_addr + len, fb_addr, len);
}
