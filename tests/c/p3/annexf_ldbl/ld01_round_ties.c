/* AF-LDBL: fesetround must drive the x87 control word as well as the MXCSR,
 * so long double (binary80, executed on the x87) follows the rounding mode.
 * Regression for the pre-fix behavior: fesetround only wrote MXCSR, so x87
 * long double arithmetic always stayed in round-to-nearest.
 *
 * Inputs are exact ties.  The ulp at 1.0 is 2^-63, so 1.0 + 2^-64 is exactly
 * halfway between 1.0 (even significand) and 1+2^-63 (odd), and 1.0 - 2^-65 is
 * exactly halfway between 1.0 and 1-2^-64 (odd; 1-2^-64 is itself a binary80
 * value, the largest below 1.0):
 *   1.0 + 2^-64: nearest -> 1.0, upward -> 1+2^-63, downward -> 1.0,
 *                towardzero -> 1.0
 *   1.0 - 2^-65: nearest -> 1.0, upward -> 1.0, downward -> 1-2^-64,
 *                towardzero -> 1-2^-64
 * Expected values are exact rational derivations, cross-checked with
 * gcc 13 + glibc fesetround (which also sets the x87 control word).
 */
#include <fenv.h>
#include <stdio.h>
#include <string.h>
// FEATURES: libc.fenv.fesetround libc.fenv.FE_TONEAREST libc.fenv.FE_UPWARD libc.fenv.FE_DOWNWARD libc.fenv.FE_TOWARDZERO
// MODE: run
// EXIT: 0
// ORACLE: gcc
volatile long double one = 1.0L;
volatile long double pt = 0x1p-64L;
volatile long double pt2 = 0x1p-65L;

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
	if (fesetround(FE_TONEAREST)) return 1;
	r = one + pt; ph(&r);
	r = one - pt2; ph(&r);
	if (fesetround(FE_UPWARD)) return 2;
	r = one + pt; ph(&r);
	r = one - pt2; ph(&r);
	if (fesetround(FE_DOWNWARD)) return 3;
	r = one + pt; ph(&r);
	r = one - pt2; ph(&r);
	if (fesetround(FE_TOWARDZERO)) return 4;
	r = one + pt; ph(&r);
	r = one - pt2; ph(&r);
	return 0;
}
