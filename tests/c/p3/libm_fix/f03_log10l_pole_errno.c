// FEATURES: libc.math.log10l libc.math.log10 lib.fenv
// EXIT: 0
// ORACLE: any
// log10l pole: log10l(+-0) sets errno = ERANGE (C23 7.12.1p5). The long
// double entry routes through the double log10 pole path, so the errno
// must survive the widening round trip.
#include <errno.h>
#include <math.h>

int main(void) {
	volatile long double pz = 0.0L, nz = -0.0L, eight = 8.0L;
	long double r;

	errno = 0;
	r = log10l(pz);
	if (!isinf(r) || !signbit(r)) return 1;
	if (errno != ERANGE) return 2;

	errno = 0;
	r = log10l(nz);
	if (!isinf(r) || !signbit(r)) return 3;
	if (errno != ERANGE) return 4;

	/* normal value: no errno */
	errno = 0;
	r = log10l(eight);
	if (!(r > 0.5L && r < 1.5L)) return 5;
	if (errno != 0) return 6;
	return 0;
}
