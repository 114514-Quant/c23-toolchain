/* AF-LDBL: the fenv management functions must cover the x87 half of the
 * environment, not just the MXCSR:
 *  - a flag raised by long double arithmetic (x87 status word) survives
 *    fegetenv/fesetenv;
 *  - feholdexcept clears it and installs non-stop; feupdateenv restores the
 *    saved flags and unions them with the ones raised while holding;
 *  - the saved rounding direction is reinstated for subsequent x87
 *    arithmetic.
 * Regression for the pre-fix behavior: fegetenv/fesetenv only moved MXCSR,
 * so the x87 flag and the x87 rounding direction were lost.
 */
#include <fenv.h>
#include <stdio.h>
#include <string.h>
// FEATURES: libc.fenv.fegetenv libc.fenv.fesetenv libc.fenv.feholdexcept libc.fenv.feupdateenv libc.fenv.fesetround libc.fenv.fetestexcept libc.fenv.FE_DIVBYZERO libc.fenv.FE_INVALID
// MODE: run
// EXIT: 0
// ORACLE: gcc
volatile long double one = 1.0L, zero = 0.0L, pt = 0x1p-64L;

static void ph(const volatile long double *p)
{
	unsigned char b[10];
	memcpy(b, p, 10);
	for (int i = 9; i >= 0; i--)
		printf("%02x", b[i]);
	putchar('\n');
}

int main(void)
{
	fenv_t env;
	volatile long double r;

	/* x87 flag survives a save/restore round trip */
	feclearexcept(FE_ALL_EXCEPT);
	r = one / zero;                              /* FE_DIVBYZERO via x87 */
	if (fegetenv(&env)) return 1;
	if (feclearexcept(FE_ALL_EXCEPT)) return 2;
	if (fetestexcept(FE_ALL_EXCEPT)) return 3;
	if (fesetenv(&env)) return 4;
	if (fetestexcept(FE_DIVBYZERO) == 0) return 5;

	/* feholdexcept + feupdateenv: union of saved and newly raised flags */
	feclearexcept(FE_ALL_EXCEPT);
	r = zero / zero;                             /* FE_INVALID via x87 */
	if (feholdexcept(&env)) return 6;
	if (fetestexcept(FE_ALL_EXCEPT)) return 7;   /* all clear while holding */
	r = 1.0L / zero;                             /* raises FE_DIVBYZERO */
	if (fetestexcept(FE_DIVBYZERO) == 0) return 8;
	if (feupdateenv(&env)) return 9;
	if (fetestexcept(FE_INVALID) == 0) return 10;
	if (fetestexcept(FE_DIVBYZERO) == 0) return 11;

	/* saved rounding direction applies to long double arithmetic */
	if (fesetround(FE_UPWARD)) return 12;
	if (fegetenv(&env)) return 13;
	if (fesetround(FE_DOWNWARD)) return 14;
	if (fesetenv(&env)) return 15;
	r = one + pt;                                /* tie: upward -> 1+2^-63 */
	ph(&r);
	return 0;
}
