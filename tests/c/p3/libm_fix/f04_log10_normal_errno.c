// FEATURES: libc.math.log10 libc.math.log10f libc.math.log10l lib.fenv
// EXIT: 0
// ORACLE: any
// log10 family on normal (finite, nonzero, non-pole) arguments must leave
// errno untouched (C23 7.12.1p5: errno only on range errors).
#include <errno.h>
#include <math.h>

int main(void) {
	volatile double d = 0.5;
	volatile float f = 0.5f;
	volatile long double l = 0.5L;
	double rd;
	float rf;
	long double rl;

	errno = 0;
	rd = log10(d);
	if (!(rd < 0.0 && rd > -1.0)) return 1;
	if (errno != 0) return 2;

	errno = 0;
	rf = log10f(f);
	if (!(rf < 0.0f && rf > -1.0f)) return 3;
	if (errno != 0) return 4;

	errno = 0;
	rl = log10l(l);
	if (!(rl < 0.0L && rl > -1.0L)) return 5;
	if (errno != 0) return 6;
	return 0;
}
