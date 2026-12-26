// FEATURES: libc.math.log10 lib.fenv
// EXIT: 0
// ORACLE: any
// log10 pole: log10(+-0) returns -inf and sets errno = ERANGE
// (C23 7.12.1p5; glibc-compatible pole handling via __math_divzero).
// Normal results must not touch errno.
#include <errno.h>
#include <math.h>

int main(void) {
	volatile double pz = 0.0, nz = -0.0, one = 1.0, seven = 7.0;
	double r;

	errno = 0;
	r = log10(pz);
	if (!isinf(r) || !signbit(r)) return 1;
	if (errno != ERANGE) return 2;

	errno = 0;
	r = log10(nz);
	if (!isinf(r) || !signbit(r)) return 3;
	if (errno != ERANGE) return 4;

	/* normal values: no errno */
	errno = 0;
	r = log10(one);
	if (r != 0.0) return 5;
	if (errno != 0) return 6;

	errno = 0;
	r = log10(seven);
	if (!(r > 0.0 && r < 2.0)) return 7;
	if (errno != 0) return 8;
	return 0;
}
