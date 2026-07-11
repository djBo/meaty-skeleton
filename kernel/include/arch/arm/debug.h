#ifndef DEBUG_H
#define DEBUG_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

void debug_mem(uint32_t addr, uint32_t len) {
    unsigned char *data = (unsigned char *) addr;
    unsigned int idx = 0;
    while (idx < len) {
        printf("%08X: ", addr + idx);
        for (unsigned int i = 0; i < 16; i++) {
            if (idx == len) {
                break;
            }
            if (i < 15) {
                printf("%02X ", data[idx]);
            } else {
                printf("%02X\r\n", data[idx]);
            }
            idx++;
        }
    }
}

#ifdef __cplusplus
}
#endif

#endif /* DEBUG_H */
