#include <math.h>

// black magic
double_t pow(double_t x, double_t y) {
	double_t out;
	asm(
			"fyl2x;"
			"fld %%st;"
			"frndint;"
			"fsub %%st,%%st(1);"
			"fxch;"
			"fchs;"
			"f2xm1;"
			"fld1;"
			"faddp;"
			"fxch;"
			"fld1;"
			"fscale;"
			"fstp %%st(1);"
			"fmulp;" : "=t"(out) : "0"(x),"u"(y) : "st(1)" );
	return out;
}
