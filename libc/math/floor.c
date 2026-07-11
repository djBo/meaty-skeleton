#include <math.h>

//https://stackoverflow.com/a/41871699/553317
double_t floor(double_t num) {
	if (num >= LLONG_MAX || num <= LLONG_MIN || num != num) {
		/* handle large values, infinities and nan */
		return num;
	}
	long long n = (long long) num;
	double_t d = (double_t) n;
	if (d == num || num >= 0) {
		return d;
	} else {
		return d - 1;
	}
}
