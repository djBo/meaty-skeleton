#include <arch/arm/mbox.h>
#include <arch/arm/mmio.h>

#ifdef USE_PROP

volatile unsigned int __attribute__((aligned(16))) mbox[36];

#define MBOX_BASE       (MMIO_BASE+0x0000B880)
#define MBOX_READ       ((volatile unsigned int*)(MBOX_BASE+0x0))
#define MBOX_POLL       ((volatile unsigned int*)(MBOX_BASE+0x10))
#define MBOX_SENDER     ((volatile unsigned int*)(MBOX_BASE+0x14))
#define MBOX_STATUS     ((volatile unsigned int*)(MBOX_BASE+0x18))
#define MBOX_CONFIG     ((volatile unsigned int*)(MBOX_BASE+0x1C))
#define MBOX_WRITE      ((volatile unsigned int*)(MBOX_BASE+0x20))
#define MBOX_RESPONSE   0x80000000
#define MBOX_FULL       0x80000000
#define MBOX_EMPTY      0x40000000

int mbox_call(unsigned char ch)
{
    unsigned int r = (((unsigned int)((unsigned long)&mbox) &~ 0xF) | (ch & 0xF));
    /* wait until we can write to the mailbox */
    do {asm volatile("nop");} while (*MBOX_STATUS & MBOX_FULL);
    /* write the address of our message to the mailbox with channel identifier */
    asm volatile ("MCR p15, 0, %0, c7, c14, 1" : : "r" (r) : "memory");
    *MBOX_WRITE = r;
    /* now wait for the response */
    while (1) {
        /* is there a response? */
        do {asm volatile("nop");} while(*MBOX_STATUS & MBOX_EMPTY);
        /* is it a response to our message? */
        if (r == *MBOX_READ)
            /* is it a valid successful response? */
            return mbox[1]==MBOX_RESPONSE;
    }
    return 0;
}

#else

mail_message_t mailbox_read(int channel) {
    mail_status_t stat;
    mail_message_t res;

    do {
        do {
            stat.as_int = mmio_read(MBOX_STATUS);
        } while (stat.empty);
        res.as_int = mmio_read(MBOX_READ);
    } while (res.channel != channel);

    return res;
}

void mailbox_send(mail_message_t msg, int channel) {
    mail_status_t stat;
    msg.channel = channel;

    do {
        stat.as_int = mmio_read(MBOX_STATUS);
    } while (stat.full);

    // send the message
    mmio_write(MBOX_WRITE, msg.as_int);
}

#endif
