#ifndef _MATH_H
#define _MATH_H 1

#include <sys/cdefs.h>

#ifdef __cplusplus
extern "C" {
#endif

//http://www.cplusplus.com/reference/climits/
#define LLONG_MAX 9223372036854775807
#define LLONG_MIN -9223372036854775807

#define M_E  2.71828182845904523536028747135266
#define M_PI 3.14159265358979323846264338327950

typedef float float_t;
typedef double double_t;

double_t fmod(double_t x, double_t m);
double_t fabs(double_t x);
double_t sin(double_t x);
double_t cos(double_t x);
double_t pow(double_t x, double_t y);

double_t floor(double_t num);
double_t round(double_t num);

unsigned int color(unsigned int r, unsigned int g, unsigned int b);
int map(int input, int input_start, int input_end, int output_start, int output_end);

void fprintf(double_t x, unsigned int d);

#ifdef __cplusplus
}
#endif

#endif /* _MATH_H */
