// FEATURES: libc.math.rintl lib.fenv
// EXIT: 0
// ORACLE: any
// rintl rounds to even and raises FE_INEXACT exactly when the result
// differs from the argument (C23 7.12.9.6, F.10.6.6).
#include <fenv.h>
#include <math.h>

int main(void) {
	volatile long double x;
	long double r;

	feclearexcept(FE_ALL_EXCEPT);
	x = 2.5L;
	r = rintl(x);
	if (r != 2.0L) return 1;
	if (!fetestexcept(FE_INEXACT)) return 2;

	feclearexcept(FE_ALL_EXCEPT);
	x = 2.0L;
	r = rintl(x);
	if (r != 2.0L) return 3;
	if (fetestexcept(FE_INEXACT)) return 4;

	feclearexcept(FE_ALL_EXCEPT);
	x = 0.5L;
	r = rintl(x);
	if (r != 0.0L) return 5;
	if (!fetestexcept(FE_INEXACT)) return 6;

	feclearexcept(FE_ALL_EXCEPT);
	x = -0.5L;
	r = rintl(x);
	if (r != 0.0L || !signbit(r)) return 7;
	if (!fetestexcept(FE_INEXACT)) return 8;

	feclearexcept(FE_ALL_EXCEPT);
	x = 3.5L;
	r = rintl(x);
	if (r != 4.0L) return 9;
	if (!fetestexcept(FE_INEXACT)) return 10;
	return 0;
}
