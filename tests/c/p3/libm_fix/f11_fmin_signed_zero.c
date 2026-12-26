// FEATURES: libc.math.fmin libc.math.fminf libc.math.fminl lib.fenv
// EXIT: 0
// fmin family: when both operands are zeros of either sign, the result is
// -0 unless both are positive zeros (C23 F.10.2.4, glibc-compatible
// ordering). NaN handling must be unaffected.
#include <math.h>

int main(void) {
	volatile double pz = 0.0, nz = -0.0, mone = -1.0, one = 1.0;
	volatile float fpz = 0.0f, fnz = -0.0f;
	volatile long double lpz = 0.0L, lnz = -0.0L;
	double r;

	r = fmin(pz, nz);
	if (r != 0.0 || !signbit(r)) return 1;
	r = fmin(nz, pz);
	if (r != 0.0 || !signbit(r)) return 2;
	r = fmin(nz, nz);
	if (r != 0.0 || !signbit(r)) return 3;
	r = fmin(pz, pz);
	if (r != 0.0 || signbit(r)) return 4;
	r = fmin(pz, one);
	if (r != 0.0 || signbit(r)) return 5;
	r = fmin(mone, pz);
	if (r != -1.0) return 6;

	/* NaN handling unchanged */
	r = fmin(NAN, nz);
	if (r != 0.0 || !signbit(r)) return 7;
	r = fmin(nz, NAN);
	if (r != 0.0 || !signbit(r)) return 8;

	r = (double)fminf(fpz, fnz);
	if (r != 0.0 || !signbit(r)) return 9;
	r = (double)fminf(fnz, fpz);
	if (r != 0.0 || !signbit(r)) return 10;
	r = (double)fminf(fpz, fpz);
	if (r != 0.0 || signbit(r)) return 11;

	r = fminl(lpz, lnz);
	if (r != 0.0 || !signbit(r)) return 12;
	r = fminl(lnz, lpz);
	if (r != 0.0 || !signbit(r)) return 13;
	return 0;
}
