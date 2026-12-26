// FEATURES: libc.math.lrint libc.math.llrint lib.fenv
// EXIT: 0
// ORACLE: any
// lrint/llrint round to even in the default mode and raise FE_INEXACT
// exactly when the result differs from the argument (C23 7.12.9.7,
// F.10.6.7).
#include <fenv.h>
#include <math.h>

int main(void) {
	volatile double x;

	feclearexcept(FE_ALL_EXCEPT);
	x = 2.5;
	if (lrint(x) != 2L) return 1;
	if (!fetestexcept(FE_INEXACT)) return 2;

	feclearexcept(FE_ALL_EXCEPT);
	x = 2.0;
	if (lrint(x) != 2L) return 3;
	if (fetestexcept(FE_INEXACT)) return 4;

	feclearexcept(FE_ALL_EXCEPT);
	x = -2.5;
	if (lrint(x) != -2L) return 5;
	if (!fetestexcept(FE_INEXACT)) return 6;

	feclearexcept(FE_ALL_EXCEPT);
	x = 2.5;
	if (llrint(x) != 2LL) return 7;
	if (!fetestexcept(FE_INEXACT)) return 8;

	feclearexcept(FE_ALL_EXCEPT);
	x = 2.0;
	if (llrint(x) != 2LL) return 9;
	if (fetestexcept(FE_INEXACT)) return 10;

	feclearexcept(FE_ALL_EXCEPT);
	x = 0.5;
	if (lrint(x) != 0L) return 11;
	if (!fetestexcept(FE_INEXACT)) return 12;
	return 0;
}
