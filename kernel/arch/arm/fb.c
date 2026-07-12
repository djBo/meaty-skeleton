#include <kernel/fb.h>
#include <kernel/font.h>
#include <arch/arm/mbox.h>
#include <arch/arm/timer.h>

#include <string.h>

#ifdef USE_PROP
#include <arch/arm/tag.h>
#endif

#define FB_MEMORY_OFFSET 0x40000000
#ifndef PREFERRED_WIDTH
    #define PREFERRED_WIDTH 800
#endif
#ifndef PREFERRED_HEIGHT
    #define PREFERRED_HEIGHT 600
#endif
#define PREFERRED_DEPTH 32

uint8_t flipped = 0;

fb_t fb;
fbcon_t fbcon = { .fg_color = 0xFFFFFF };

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
    mbox[6] = flipped ? fb.fb_height : 0;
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

    fb.fb_width = fbinit.width;          //get actual physical width
    fb.fb_height = fbinit.height;         //get actual physical height
    fb.fb_bpp = fbinit.depth;         //get number of bits per pixel
    fb.fb_pitch = fbinit.pitch;         //get number of bytes per line
    fb.fb_type = 1;         //get the actual channel order
    delay(150);
    fb.fb_size = fbinit.size;
    fbcon.chr_x = 0;
    fbcon.chr_y = 0;
    fbcon.max_x = fb.fb_width / font_width();
    fbcon.max_y = fb.fb_height / font_height();
    __builtin_printf("[fb] %dx%d (%dx%d) @ %d (%d) 0x%08X / %d (%d)\r\n", (int) fb.fb_width, (int) fb.fb_height, (int) fbinit.vwidth, (int) fbinit.vheight, fb.fb_bpp, fb.fb_type, (unsigned int) fbinit.pointer - FB_MEMORY_OFFSET, (int) fb.fb_size, (int) fb.fb_pitch);
    delay(150);
    fb.fb_addr = (unsigned char*) (uint32_t) fbinit.pointer - FB_MEMORY_OFFSET;
    fbcon.chr_x = 0;
    fbcon.chr_y = 0;
    fbcon.cursor = 0;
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
        fb.fb_width = mbox[5];          //get actual physical width
        fb.fb_height = mbox[6];         //get actual physical height
        fb.fb_bpp = mbox[20];         //get number of bits per pixel
        fb.fb_pitch = mbox[33];         //get number of bytes per line
        fb.fb_type = mbox[24];         //get the actual channel order
        fb.fb_size = mbox[29];
        fbcon.chr_x = 0;
        fbcon.chr_y = 0;
        fbcon.max_x = fb.fb_width / font_width();
        fbcon.max_y = fb.fb_height / font_height();
        __builtin_printf("[fb] %dx%d (%dx%d) @ %d (%d) 0x%08X / %d (%d)\r\n", (int) fb.fb_width, (int) fb.fb_height, mbox[10], mbox[11], fb.fb_bpp, fb.fb_type, (unsigned int) mbox[28], (int) fb.fb_size, (int) fb.fb_pitch);
        fb.fb_addr = (void*)((unsigned long)mbox[28]);
        fbcon.chr_x = 0;
        fbcon.chr_y = 0;
        fbcon.cursor = 0;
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
