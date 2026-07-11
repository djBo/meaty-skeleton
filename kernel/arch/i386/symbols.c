#include <stdio.h>

struct {
    const char* name;
    void* addr;
} ksymbols[] = {
    {"putchar", putchar},
    {"getchar", getchar},
    {"printf", printf},
    {0, 0}
};

void* klookup(const char* name) {
    for (int i = 0; ksymbols[i].name; i++)
        if (strcmp(name, ksymbols[i].name)==0)
            return ksymbols[i].addr;
    return 0;
}
