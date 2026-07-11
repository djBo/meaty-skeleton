#ifndef KERNEL_WATCHDOG_H
#define KERNEL_WATCHDOG_H

#include <arch/arm/mmio.h>

#define PM_BASE        0x20100000

#define PM_RSTC        ((volatile uint32_t*)(PM_BASE + 0x1c))
#define PM_WDOG        ((volatile uint32_t*)(PM_BASE + 0x24))

#define PM_PASSWORD    0x5A000000
#define PM_RSTC_WRCFG_FULL_RESET 0x20

static inline void reboot(void) {
	*PM_WDOG = PM_PASSWORD | 10;
	*PM_RSTC = PM_PASSWORD | PM_RSTC_WRCFG_FULL_RESET;
	while (1) ;
}
#endif /* KERNEL_WATCHDOG_H */
