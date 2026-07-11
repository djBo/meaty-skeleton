#include <math.h>

unsigned int color(unsigned int r, unsigned int g, unsigned int b) {
	return
		((r << 16) & 0xFF0000) +
		((g << 8) & 0xFF00) +
		(b & 0xFF);
}
