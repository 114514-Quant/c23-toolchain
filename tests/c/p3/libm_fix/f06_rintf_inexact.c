// FEATURES: libc.math.rintf lib.fenv
// EXIT: 0
// ORACLE: any
// rintf rounds to even and raises FE_INEXACT exactly when the result
// differs from the argument (C23 7.12.9.6, F.10.6.6).
#include <fenv.h>
#include <math.h>

int main(void) {
	volatile float x;
	float r;

	feclearexcept(FE_ALL_EXCEPT);
	x = 2.5f;
	r = rintf(x);
	if (r != 2.0f) return 1;
	if (!fetestexcept(FE_INEXACT)) return 2;

	feclearexcept(FE_ALL_EXCEPT);
	x = 2.0f;
	r = rintf(x);
	if (r != 2.0f) return 3;
	if (fetestexcept(FE_INEXACT)) return 4;

	feclearexcept(FE_ALL_EXCEPT);
	x = 0.5f;
	r = rintf(x);
	if (r != 0.0f) return 5;
	if (!fetestexcept(FE_INEXACT)) return 6;

	feclearexcept(FE_ALL_EXCEPT);
	x = -0.5f;
	r = rintf(x);
	if (r != 0.0f || !signbit(r)) return 7;
	if (!fetestexcept(FE_INEXACT)) return 8;

	feclearexcept(FE_ALL_EXCEPT);
	x = 3.5f;
	r = rintf(x);
	if (r != 4.0f) return 9;
	if (!fetestexcept(FE_INEXACT)) return 10;
	return 0;
}
