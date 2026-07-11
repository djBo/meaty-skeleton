#ifndef KERNEL_TIMER_H
#define KERNEL_TIMER_H

#include <stdint.h>
#include <stddef.h>
#include <arch/arm/mmio.h>

#define SYSTMR_LO        0x3004
#define SYSTMR_HI        0x3008

typedef int useconds_t;

struct timer_wait
{
    uint32_t trigger_value;
    int rollover;
};

int usleep(useconds_t usec);
struct timer_wait register_timer(useconds_t usec);
int compare_timer(struct timer_wait tw);

#define TIMEOUT_WAIT(stop_if_true, usec)         \
do {                                             \
    struct timer_wait tw = register_timer(usec); \
    do                                           \
    {                                            \
        if (stop_if_true)                        \
            break;                               \
    } while(!compare_timer(tw));                 \
} while(0);

// Loop <delay> times in a way that the compiler won't optimize away
static inline void delay(int32_t count) {
    asm volatile("__delay_%=: subs %[count], %[count], #1; bne __delay_%=\n"
        : "=r"(count): [count]"0"(count) : "cc");
}

#endif /* KERNEL_TIMER_H */
