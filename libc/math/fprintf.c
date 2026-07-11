#include <math.h>
#include <stdio.h>

// Crude implementation of printing a floating point number
// obv. this has it's limits
void fprintf(double_t x, unsigned int d) {
	int m = __builtin_abs((int) x);
	int r = __builtin_abs((int) ((x - m) * (__builtin_pow(10, d))));
	if (x < 0) printf("-");
	printf("%d.%d", m, r);
}
