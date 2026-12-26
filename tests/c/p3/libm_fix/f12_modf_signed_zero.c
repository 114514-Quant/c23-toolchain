// FEATURES: libc.math.modf lib.fenv
// EXIT: 0
// ORACLE: any
// modf signed zeros: the integer part of a value with |x| < 1 is a zero
// with the sign of x, and the fractional part of -0.0 is -0.0
// (C23 7.12.6.8, F.10.3.8). Locks the correct behavior the F-AUDIT probe
// mislabeled as a defect (its expectation asserted frac(-0.5) == -0.0).
#include <math.h>

int main(void) {
	volatile double x;
	double ip, f;

	x = -0.5;
	f = modf(x, &ip);
	if (f != -0.5 || !signbit(f)) return 1;
	if (ip != 0.0 || !signbit(ip)) return 2;

	x = -0.0;
	f = modf(x, &ip);
	if (f != 0.0 || !signbit(f)) return 3;
	if (ip != 0.0 || !signbit(ip)) return 4;

	x = 0.5;
	f = modf(x, &ip);
	if (f != 0.5 || signbit(f)) return 5;
	if (ip != 0.0 || signbit(ip)) return 6;

	x = -1.5;
	f = modf(x, &ip);
	if (f != -0.5 || !signbit(f)) return 7;
	if (ip != -1.0 || !signbit(ip)) return 8;

	x = 1.5;
	f = modf(x, &ip);
	if (f != 0.5 || signbit(f)) return 9;
	if (ip != 1.0 || signbit(ip)) return 10;

	x = 1.0;
	f = modf(x, &ip);
	if (f != 0.0 || signbit(f)) return 11;
	if (ip != 1.0) return 12;
	return 0;
}
