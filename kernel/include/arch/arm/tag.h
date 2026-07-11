#ifndef KERNEL_TAG_H
#define KERNEL_TAG_H

#include <stdint.h>
#include <stddef.h>

// https://github.com/raspberrypi/firmware/wiki/Mailbox-property-interface

#define TAG_LAST                      0x00000000
#define TAG_GET_FIRMWARE_REVISION     0x00000001
#define TAG_GET_BOARD_MODEL           0x00010001
#define TAG_GET_BOARD_REVISION        0x00010002
#define TAG_GET_BOARD_MAC             0x00010003
#define TAG_GET_BOARD_SERIAL          0x00010004
#define TAG_GET_ARM_MEMORY            0x00010005
#define TAG_GET_VC_MEMORY             0x00010006
#define TAG_GET_CLOCKS                0x00010007

#define TAG_GET_COMMAND_LINE          0x00050001

#define TAG_GET_DMA_CHANNELS          0x00060001
#define TAG_GET_POWER_STATE           0x00020001
#define TAG_GET_TIMING                0x00020002
#define TAG_SET_POWER_STATE           0x00028001

#define TAG_GET_CLOCK_STATE           0x00030001
#define TAG_SET_CLOCK_STATE           0x00038001
#define TAG_GET_CLOCK_RATE            0x00030002

#define TAG_GET_LED_STATUS            0x00030041
#define TAG_TEST_LED_STATUS           0x00034041
#define TAG_SET_LED_STATUS            0x00038041

#define TAG_GET_CLOCK_RATE_MEASURED   0x00030047
#define TAG_SET_CLOCK_RATE            0x00038002
#define TAG_GET_MAX_CLOCK_RATE        0x00030004
#define TAG_GET_MIN_CLOCK_RATE        0x00030007
#define TAG_GET_TURBO                 0x00030009
#define TAG_SET_TURBO                 0x00038009

#define TAG_GET_VOLTAGE               0x00030003
#define TAG_SET_VOLTAGE               0x00038003
#define TAG_GET_MAX_VOLTAGE           0x00030005
#define TAG_GET_MIN_VOLTAGE           0x00030008
#define TAG_GET_TEMP                  0x00030006

#define TAG_VC_ALLOC                  0x0003000c
#define TAG_VC_LOCK                   0x0003000d
#define TAG_VC_UNLOCK                 0x0003000e
#define TAG_VC_FREE                   0x0003000f
#define TAG_VC_EXEC                   0x00030010

#define TAG_GET_DISPMANX_HANDLE       0x00030014

#define TAG_GET_EDID                  0x00030020

#define TAG_FB_ALLOC                  0x00040001
#define TAG_FB_FREE                   0x00048001
#define TAG_FB_BLANK                  0x00040002
#define TAG_FB_GET_DISPLAY_DIMENSION  0x00040003
#define TAG_FB_TEST_DISPLAY_DIMENSION 0x00044003
#define TAG_FB_SET_DISPLAY_DIMENSION  0x00048003
#define TAG_FB_GET_VIRTUAL_DIMENSION  0x00040004
#define TAG_FB_TEST_VIRTUAL_DIMENSION 0x00044004
#define TAG_FB_SET_VIRTUAL_DIMENSION  0x00048004
#define TAG_FB_GET_DEPTH              0x00040005
#define TAG_FB_TEST_DEPTH             0x00044005
#define TAG_FB_SET_DEPTH              0x00048005
#define TAG_FB_GET_PIXEL_ORDER        0x00040006
#define TAG_FB_TEST_PIXEL_ORDER       0x00044006
#define TAG_FB_SET_PIXEL_ORDER        0x00048006
#define TAG_FB_GET_ALPHA_MODE         0x00040007
#define TAG_FB_TEST_ALPHA_MODE        0x00044007
#define TAG_FB_SET_ALPHA_MODE         0x00048007
#define TAG_FB_GET_PITCH              0x00040008
#define TAG_FB_GET_VIRTUAL_OFFSET     0x00040009
#define TAG_FB_TEST_VIRTUAL_OFFSET    0x00044009
#define TAG_FB_SET_VIRTUAL_OFFSET     0x00048009
#define TAG_FB_GET_OVERSCAN           0x0004000a
#define TAG_FB_TEST_OVERSCAN          0x0004400a
#define TAG_FB_SET_OVERSCAN           0x0004800a
#define TAG_FB_GET_PALETTE            0x0004000b
#define TAG_FB_TEST_PALETTE           0x0004400b
#define TAG_FB_SET_PALETTE            0x0004800b
#define TAG_FB_SET_CURSOR_INFO        0x00008010
#define TAG_FB_SET_CURSOR_STATE       0x00008011

#endif /* KERNEL_TAG_H */
