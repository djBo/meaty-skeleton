#include <math.h>

double_t fmod(double_t x, double_t m) {
	double_t result;
	__asm__ __volatile__ ("1: fprem\n\t"
			"fnstsw %%ax\n\t"
			"sahf\n\t"
			"jp 1b"
			: "=t"(result) : "0"(x), "u"(m) : "ax", "cc");
	return result;
}
