// FEATURES: libc.math.fmax libc.math.fmaxf libc.math.fmaxl lib.fenv
// EXIT: 0
// fmax family: when both operands are zeros of either sign, the result is
// +0 unless both are negative zeros (C23 F.10.2.3, glibc-compatible
// ordering). NaN handling must be unaffected.
#include <math.h>

int main(void) {
	volatile double pz = 0.0, nz = -0.0, one = 1.0;
	volatile float fpz = 0.0f, fnz = -0.0f;
	volatile long double lpz = 0.0L, lnz = -0.0L;
	double r;

	r = fmax(pz, nz);
	if (r != 0.0 || signbit(r)) return 1;
	r = fmax(nz, pz);
	if (r != 0.0 || signbit(r)) return 2;
	r = fmax(nz, nz);
	if (r != 0.0 || !signbit(r)) return 3;
	r = fmax(pz, pz);
	if (r != 0.0 || signbit(r)) return 4;
	r = fmax(nz, -one);
	if (r != 0.0 || !signbit(r)) return 5;
	r = fmax(one, nz);
	if (r != 1.0) return 6;

	/* NaN handling unchanged */
	r = fmax(NAN, pz);
	if (r != 0.0 || signbit(r)) return 7;
	r = fmax(pz, NAN);
	if (r != 0.0 || signbit(r)) return 8;

	r = (double)fmaxf(fnz, fpz);
	if (r != 0.0 || signbit(r)) return 9;
	r = (double)fmaxf(fpz, fnz);
	if (r != 0.0 || signbit(r)) return 10;
	r = (double)fmaxf(fnz, fnz);
	if (r != 0.0 || !signbit(r)) return 11;

	r = (double)fmaxl(lnz, lpz);
	if (r != 0.0 || signbit(r)) return 12;
	r = (double)fmaxl(lpz, lnz);
	if (r != 0.0 || signbit(r)) return 13;
	r = (double)fmaxl(lnz, lnz);
	if (r != 0.0 || !signbit(r)) return 14;
	return 0;
}
