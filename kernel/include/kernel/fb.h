#ifndef KERNEL_FB_H
#define KERNEL_FB_H

#define FB_FAST_RECT

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <kernel/font.h>

enum color {
	COLOR_BLACK = 0x00000000,
	COLOR_BLUE = 0x000000AA,
	COLOR_GREEN = 0x0000AA00,
	COLOR_CYAN = 0x0000AAAA,
	COLOR_RED = 0x00AA0000,
	COLOR_MAGENTA = 0x00AA00AA,
	COLOR_BROWN = 0x00AA5000,
	COLOR_LIGHT_GREY = 0x00AAAAAA,
	COLOR_DARK_GREY = 0x00555555,
	COLOR_LIGHT_BLUE = 0x005555FF,
	COLOR_LIGHT_GREEN = 0x0055FF55,
	COLOR_LIGHT_CYAN = 0x0055FFFF,
	COLOR_LIGHT_RED = 0x00FF5555,
	COLOR_LIGHT_MAGENTA = 0x00FF55FF,
	COLOR_YELLOW = 0x00FFFF55,
	COLOR_WHITE = 0x00FFFFFF,
};

static const int colors[] = {
	COLOR_BLACK,
	COLOR_BLUE,
	COLOR_GREEN,
	COLOR_CYAN,
	COLOR_RED,
	COLOR_MAGENTA,
	COLOR_BROWN,
	COLOR_LIGHT_GREY,
	COLOR_DARK_GREY,
	COLOR_LIGHT_BLUE,
	COLOR_LIGHT_GREEN,
	COLOR_LIGHT_CYAN,
	COLOR_LIGHT_RED,
	COLOR_LIGHT_MAGENTA,
	COLOR_YELLOW,
	COLOR_WHITE,
};

static const int num_colors = sizeof(colors) / sizeof(int);

typedef struct fb_t {
    unsigned char *fb_addr;
    uint32_t fb_width;
    uint32_t fb_height;
    uint32_t fb_pitch;
    uint8_t fb_bpp;
    uint8_t fb_type;
    uint32_t fb_size;
    uint8_t fb_con;
} fb_t;

typedef struct fbcon_t {
    uint32_t bg_color;
    uint32_t fg_color;
    uint32_t chr_x;
    uint32_t chr_y;
    uint32_t max_x;
    uint32_t max_y;
    uint8_t cursor;
} fbcon_t;

extern fb_t fb;
extern fbcon_t fbcon;


//void fb_cursor(void);
//void fb_putch(uint8_t c);

//void fb_char(unsigned char c, unsigned int x, unsigned int y, unsigned int fgcolor, unsigned int bgcolor);

void fb_flip(void);
void fb_rainbow(void);

void fb_char(unsigned char c, unsigned int x, unsigned int y, unsigned int fgcolor, unsigned int bgcolor);
void fb_clear(void);
void fb_color(uint32_t foreground, uint32_t background);
void fb_con(uint8_t enabled);
void fb_cursor(void);
void fb_plot(unsigned int x, unsigned int y, unsigned int color);
void fb_putchar(uint8_t c);
void fb_rect(unsigned int x, unsigned int y, unsigned int w, unsigned int h, unsigned int color);
void fb_set(uint64_t addr);
void fb_vscroll(uint8_t y);

void fb_init(void *ctx);

#endif /* KERNEL_FB_H */
