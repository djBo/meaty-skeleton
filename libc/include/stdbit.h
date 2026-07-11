#ifndef _STDBIT_H
#define _STDBIT_H 1

#include <sys/cdefs.h>

#ifdef __cplusplus
extern "C" {
#endif

// Macros used in the bitset algorithms.
#define INDEX_FROM_BIT(a) (a/(8*4))
#define OFFSET_FROM_BIT(a) (a%(8*4))

#ifdef __cplusplus
}
#endif

#endif /* _STDBIT_H */
