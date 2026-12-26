/* AF-LDBL: long double rounding at an exact tie with negative operands.
 * t3 = 0x1.8p-63L = 3*2^-64 is exact; 1.0 + t3 = 1 + 1.5 ulp is exactly
 * halfway between 1+2^-63 and 1+2^-62, so each mode gives a distinct pair
 * of answers once the negative tie -(1 + 1.5 ulp) is added (nearest-even
 * and upward both pick the even/greater neighbor on the positive side but
 * differ on the negative side, and so on):
 *   positive tie: nearest/upward -> 1+2^-62, downward/towardzero -> 1+2^-63
 *   negative tie: nearest/downward -> -(1+2^-62), upward/towardzero -> -(1+2^-63)
 * Exact rational derivation, cross-checked against gcc 13 + glibc by the
 * Leader (no gcc on the runtime).
 */
#include <fenv.h>
#include <stdio.h>
#include <string.h>
// FEATURES: libc.fenv.fesetround libc.fenv.FE_TONEAREST libc.fenv.FE_UPWARD libc.fenv.FE_DOWNWARD libc.fenv.FE_TOWARDZERO
// MODE: run
// EXIT: 0
// ORACLE: gcc
volatile long double one = 1.0L, t3 = 0x1.8p-63L;
volatile long double none = -1.0L, nt3 = -0x1.8p-63L;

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
	r = one + t3; ph(&r);
	r = none + nt3; ph(&r);
	if (fesetround(FE_UPWARD)) return 2;
	r = one + t3; ph(&r);
	r = none + nt3; ph(&r);
	if (fesetround(FE_DOWNWARD)) return 3;
	r = one + t3; ph(&r);
	r = none + nt3; ph(&r);
	if (fesetround(FE_TOWARDZERO)) return 4;
	r = one + t3; ph(&r);
	r = none + nt3; ph(&r);
	return 0;
}
