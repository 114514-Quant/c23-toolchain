// FEATURES: libc.math.nearbyint libc.math.nearbyintf libc.math.nearbyintl lib.fenv
// EXIT: 0
// ORACLE: any
// nearbyint rounds like rint but NEVER raises the inexact exception
// (C23 7.12.9.5: "does not raise the inexact exception").
#include <fenv.h>
#include <math.h>

int main(void) {
	volatile double d = 2.5, d2 = 2.0;
	volatile float f = 2.5f;
	volatile long double l = 2.5L;
	double r;

	feclearexcept(FE_ALL_EXCEPT);
	r = nearbyint(d);
	if (r != 2.0) return 1;
	if (fetestexcept(FE_INEXACT)) return 2;

	feclearexcept(FE_ALL_EXCEPT);
	r = nearbyint(d2);
	if (r != 2.0) return 3;
	if (fetestexcept(FE_INEXACT)) return 4;

	feclearexcept(FE_ALL_EXCEPT);
	r = (double)nearbyintf(f);
	if (r != 2.0) return 5;
	if (fetestexcept(FE_INEXACT)) return 6;

	feclearexcept(FE_ALL_EXCEPT);
	r = (double)nearbyintl(l);
	if (r != 2.0) return 7;
	if (fetestexcept(FE_INEXACT)) return 8;

	feclearexcept(FE_ALL_EXCEPT);
	d = -2.5;
	r = nearbyint(d);
	if (r != -2.0) return 9;
	if (fetestexcept(FE_INEXACT)) return 10;
	return 0;
}
