#include <math.h>

double_t sin(double_t x) {
	double_t result;
	__asm__ __volatile__ ("fsin" : "=t"(result) : "0"(x));
	return result;
}
