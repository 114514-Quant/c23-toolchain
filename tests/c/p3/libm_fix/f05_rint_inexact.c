// FEATURES: libc.math.rint lib.fenv
// EXIT: 0
// ORACLE: any
// rint rounds to even (C23 7.12.9.6: current rounding mode, default
// round-to-nearest-even) and raises FE_INEXACT exactly when the result
// differs from the argument (C23 7.12.9.6, F.10.6.6).
#include <fenv.h>
#include <math.h>

int main(void) {
	volatile double x;
	double r;

	feclearexcept(FE_ALL_EXCEPT);
	x = 2.5;
	r = rint(x);
	if (r != 2.0) return 1;
	if (!fetestexcept(FE_INEXACT)) return 2;

	feclearexcept(FE_ALL_EXCEPT);
	x = 2.0;
	r = rint(x);
	if (r != 2.0) return 3;
	if (fetestexcept(FE_INEXACT)) return 4;

	feclearexcept(FE_ALL_EXCEPT);
	x = -2.5;
	r = rint(x);
	if (r != -2.0) return 5;
	if (!fetestexcept(FE_INEXACT)) return 6;

	feclearexcept(FE_ALL_EXCEPT);
	x = 0.5;
	r = rint(x);
	if (r != 0.0) return 7;
	if (!fetestexcept(FE_INEXACT)) return 8;

	feclearexcept(FE_ALL_EXCEPT);
	x = -0.5;
	r = rint(x);
	if (r != 0.0 || !signbit(r)) return 9;
	if (!fetestexcept(FE_INEXACT)) return 10;

	feclearexcept(FE_ALL_EXCEPT);
	x = 1.5;
	r = rint(x);
	if (r != 2.0) return 11;
	if (!fetestexcept(FE_INEXACT)) return 12;

	feclearexcept(FE_ALL_EXCEPT);
	x = 3.5;
	r = rint(x);
	if (r != 4.0) return 13;
	if (!fetestexcept(FE_INEXACT)) return 14;

	feclearexcept(FE_ALL_EXCEPT);
	x = -3.5;
	r = rint(x);
	if (r != -4.0) return 15;
	if (!fetestexcept(FE_INEXACT)) return 16;
	return 0;
}
