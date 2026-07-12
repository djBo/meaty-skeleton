#ifndef KERNEL_MBOX_H
#define KERNEL_MBOX_H

#include <stdint.h>
#include <stddef.h>

#define MBOX_REQUEST    0

/* channels */
#define MBOX_CH_POWER   0
#define MBOX_CH_FB      1
#define MBOX_CH_VUART   2
#define MBOX_CH_VCHIQ   3
#define MBOX_CH_LEDS    4
#define MBOX_CH_BTNS    5
#define MBOX_CH_TOUCH   6
#define MBOX_CH_COUNT   7
#define MBOX_CH_PROP    8

struct mbox_property_tag {
    uint32_t id;
    uint32_t buffer_size;
    volatile uint32_t status;
    volatile uint32_t buffer[];
};

struct mbox_property_message {
     uint32_t size;
     volatile uint32_t status;
     struct mbox_property_tag tags[];
} __attribute__((aligned(16)));

extern volatile unsigned int mbox[36];
int mbox_call(unsigned char ch);

#endif /* KERNEL_MBOX_H */
