#include <math.h>

//https://stackoverflow.com/a/5732390/553317
int map(int input, int input_start, int input_end, int output_start, int output_end) {
	double slope = 1.0 * (output_end - output_start) / (input_end - input_start);
	return output_start + round(slope * (input - input_start));
}
