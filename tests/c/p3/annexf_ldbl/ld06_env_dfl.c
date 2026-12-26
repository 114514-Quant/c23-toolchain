/* AF-LDBL: FE_DFL_ENV and FE_DFL_MODE must restore the x87 default control
 * word (extended precision, round-to-nearest), not only the MXCSR.
 * Regression for the pre-fix behavior: after fesetround(FE_UPWARD) the x87
 * control word stayed upward, so long double tie arithmetic kept rounding
 * upward even after fesetenv(FE_DFL_ENV) / fesetmode(FE_DFL_MODE).
 */
#include <fenv.h>
#include <stdio.h>
#include <string.h>
// FEATURES: libc.fenv.FE_DFL_ENV libc.fenv.FE_DFL_MODE libc.fenv.fesetenv libc.fenv.fesetmode libc.fenv.fesetround libc.fenv.fegetround
// MODE: run
// EXIT: 0
// ORACLE: gcc
volatile long double one = 1.0L;
volatile long double pt = 0x1p-64L;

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
	volatile long double r;

	if (fesetround(FE_UPWARD)) return 1;
	if (fesetenv(FE_DFL_ENV)) return 2;
	if (fegetround() != FE_TONEAREST) return 3;
	r = one + pt;                     /* tie: nearest-even -> 1.0 */
	ph(&r);

	if (fesetround(FE_DOWNWARD)) return 4;
	if (fesetmode(FE_DFL_MODE)) return 5;
	if (fegetround() != FE_TONEAREST) return 6;
	r = one + pt;                     /* tie: nearest-even -> 1.0 */
	ph(&r);
	return 0;
}
