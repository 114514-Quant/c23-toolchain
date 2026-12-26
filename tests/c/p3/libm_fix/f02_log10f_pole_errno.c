// FEATURES: libc.math.log10f lib.fenv
// EXIT: 0
// ORACLE: any
// log10f pole: log10f(+-0) returns -inf and sets errno = ERANGE
// (C23 7.12.1p5). Normal results must not touch errno.
#include <errno.h>
#include <math.h>

int main(void) {
	volatile float pz = 0.0f, nz = -0.0f, half = 0.5f;
	float r;

	errno = 0;
	r = log10f(pz);
	if (!isinf(r) || !signbit(r)) return 1;
	if (errno != ERANGE) return 2;

	errno = 0;
	r = log10f(nz);
	if (!isinf(r) || !signbit(r)) return 3;
	if (errno != ERANGE) return 4;

	/* normal value: no errno */
	errno = 0;
	r = log10f(half);
	if (!(r < 0.0f && r > -1.0f)) return 5;
	if (errno != 0) return 6;
	return 0;
}
