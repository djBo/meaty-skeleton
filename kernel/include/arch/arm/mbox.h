#ifndef KERNEL_MBOX_H
#define KERNEL_MBOX_H

#include <stdint.h>
#include <stddef.h>

// #define USE_PROP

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

#ifdef USE_PROP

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

#else

enum {
    // The offsets for Mailbox registers
    MBOX_BASE     = 0xB880,
    MBOX_READ     = (MBOX_BASE + 0x00),
    MBOX_POLL     = (MBOX_BASE + 0x10),
    MBOX_SENDER   = (MBOX_BASE + 0x14),
    MBOX_STATUS   = (MBOX_BASE + 0x18),
    MBOX_CONFIG   = (MBOX_BASE + 0x1C),
    MBOX_WRITE    = (MBOX_BASE + 0x20),
    MBOX_RESPONSE = 0x80000000,
    MBOX_FULL     = 0x80000000,
    MBOX_EMPTY    = 0x40000000
};

typedef union mail_message {
    struct {
        uint8_t channel: 4;
        uint32_t data: 28;
    };
    uint32_t as_int;
} mail_message_t __attribute__((aligned(16)));

typedef union mail_status {
    struct {
        uint32_t reserved: 30;
        uint8_t empty: 1;
        uint8_t full:1;
    };
    uint32_t as_int;
} mail_status_t;

mail_message_t mailbox_read(int channel);
void mailbox_send(mail_message_t msg, int channel);

#endif

#endif /* KERNEL_MBOX_H */
