#ifndef KERNEL_GPIO_H
#define KERNEL_GPIO_H

#include <stdint.h>
#include <stddef.h>
/*

3v3         01  02        5v
GPIO2       03  04        5v
GPIO3       
















*/




enum {
    // The offsets for reach register.
    GPIO_BASE = 0x200000,

    GPFSEL0 = (GPIO_BASE + 0x00), // GPIO Function Select 0
    GPFSEL1 = (GPIO_BASE + 0x04), // GPIO Function Select 1
    GPFSEL2 = (GPIO_BASE + 0x08), // GPIO Function Select 2
    GPFSEL3 = (GPIO_BASE + 0x0C), // GPIO Function Select 3
    GPFSEL4 = (GPIO_BASE + 0x10), // GPIO Function Select 4
    GPFSEL5 = (GPIO_BASE + 0x14), // GPIO Function Select 5

    GPSET0  = (GPIO_BASE + 0x1C), // GPIO Pin Output Set 0
    GPSET1  = (GPIO_BASE + 0x20), // GPIO Pin Output Set 1

    GPCLR0  = (GPIO_BASE + 0x28), // GPIO Pin Output Clear 0
    GPCLR1  = (GPIO_BASE + 0x2C), // GPIO Pin Output Clear 1

    GPLEV0  = (GPIO_BASE + 0x34), // GPIO Pin Level 0
    GPLEV1  = (GPIO_BASE + 0x38), // GPIO Pin Level 1

    GPEDS0  = (GPIO_BASE + 0x40), // GPIO Pin Event Detect Status 0
    GPEDS1  = (GPIO_BASE + 0x44), // GPIO Pin Event Detect Status 1

    GPREN0  = (GPIO_BASE + 0x4C), // GPIO Pin Rising Edge Detect Enable 0
    GPREN1  = (GPIO_BASE + 0x50), // GPIO Pin Rising Edge Detect Enable 1

    GPFEN0  = (GPIO_BASE + 0x58), // GPIO Pin Falling Edge Detect Enable 0
    GPFEN1  = (GPIO_BASE + 0x5C), // GPIO Pin Falling Edge Detect Enable 1

    GPHEN0  = (GPIO_BASE + 0x64), // GPIO Pin High Detect Enable 0
    GPHEN1  = (GPIO_BASE + 0x68), // GPIO Pin High Detect Enable 1

    GPLEN0  = (GPIO_BASE + 0x70), // GPIO Pin Low Detect Enable 0
    GPLEN1  = (GPIO_BASE + 0x74), // GPIO Pin Low Detect Enable 1

    GPAREN0 = (GPIO_BASE + 0x7C), // GPIO Pin Async. Rising Edge Detect 0
    GPAREN1 = (GPIO_BASE + 0x80), // GPIO Pin Async. Rising Edge Detect 1

    GPAFEN0 = (GPIO_BASE + 0x88), // GPIO Pin Async. Falling Edge Detect 0
    GPAFEN1 = (GPIO_BASE + 0x8C), // GPIO Pin Async. Falling Edge Detect 1

    GPPUD   = (GPIO_BASE + 0x94), // GPIO Pin Pull-up/down Enable

    GPPUDCLK0 = (GPIO_BASE + 0x98), // GPIO Pin Pull-up/down Enable Clock 0
    GPPUDCLK1 = (GPIO_BASE + 0x9C), // GPIO Pin Pull-up/down Enable Clock 1
};

#endif /* KERNEL_GPIO_H */
