/* AF-LDBL: long double arithmetic runs on the x87, so its exception flags
 * are raised in the x87 status word.  fetestexcept must see them.
 * Regression for the pre-fix behavior: fetestexcept only read MXCSR, so
 * every check below returned 0 and this test failed.
 * Expected results per IEEE 754 (masked responses):
 *   1/0 -> FE_DIVBYZERO, 0/0 -> FE_INVALID, MAX*2 -> FE_OVERFLOW|FE_INEXACT,
 *   MIN/3 -> FE_UNDERFLOW|FE_INEXACT, 1/3 -> FE_INEXACT only.
 */
#include <fenv.h>
#include <float.h>
// FEATURES: libc.fenv.feclearexcept libc.fenv.fetestexcept libc.fenv.FE_ALL_EXCEPT libc.fenv.FE_DIVBYZERO libc.fenv.FE_INVALID libc.fenv.FE_OVERFLOW libc.fenv.FE_UNDERFLOW libc.fenv.FE_INEXACT
// MODE: run
// EXIT: 0
// ORACLE: gcc
volatile long double one = 1.0L, zero = 0.0L, two = 2.0L, three = 3.0L;
volatile long double huge = LDBL_MAX, tiny = LDBL_MIN;

int main(void)
{
	volatile long double r;
	feclearexcept(FE_ALL_EXCEPT);
	r = one / zero;                       /* divide-by-zero -> +inf */
	if (fetestexcept(FE_DIVBYZERO) == 0) return 1;
	if (fetestexcept(FE_INVALID) != 0) return 2;
	if (fetestexcept(FE_ALL_EXCEPT) != FE_DIVBYZERO) return 3;

	feclearexcept(FE_ALL_EXCEPT);
	r = zero / zero;                      /* invalid -> qNaN */
	if (fetestexcept(FE_INVALID) == 0) return 4;
	if (fetestexcept(FE_ALL_EXCEPT) != FE_INVALID) return 5;

	feclearexcept(FE_ALL_EXCEPT);
	r = huge * two;                       /* overflow -> inf, inexact */
	if (fetestexcept(FE_INEXACT) == 0) return 7;
	if (fetestexcept(FE_ALL_EXCEPT) != (FE_OVERFLOW | FE_INEXACT)) return 8;

	feclearexcept(FE_ALL_EXCEPT);
	r = tiny / three;                     /* inexact subnormal -> underflow */
	if (fetestexcept(FE_UNDERFLOW) == 0) return 9;
	if (fetestexcept(FE_INEXACT) == 0) return 10;
	if (fetestexcept(FE_ALL_EXCEPT) != (FE_UNDERFLOW | FE_INEXACT)) return 11;

	feclearexcept(FE_ALL_EXCEPT);
	r = one / three;                      /* inexact only */
	if (fetestexcept(FE_INEXACT) == 0) return 12;
	if (fetestexcept(FE_ALL_EXCEPT) != FE_INEXACT) return 13;
	return 0;
}
