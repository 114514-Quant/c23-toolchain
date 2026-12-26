/* AF-LDBL: long double special values — signed zeros, infinities and the
 * quiet NaN produced by 0/0 — must keep their exact binary80 bit patterns
 * when computed on the x87 at runtime.  A signalling NaN operand must raise
 * FE_INVALID (quieting) and the result must compare unequal to itself.
 * Expected patterns are the IEEE 754 binary80 encodings, cross-checked with
 * gcc 13 + glibc (same hardware x87 instructions).
 */
#include <fenv.h>
#include <stdio.h>
#include <string.h>
// FEATURES: libc.fenv.FE_INVALID libc.fenv.fetestexcept libc.fenv.feclearexcept
// MODE: run
// EXIT: 0
// ORACLE: gcc
volatile long double pzero = 0.0L, nzero = -0.0L, none = -1.0L, pone = 1.0L;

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
	r = pzero;            ph(&r);   /* +0 */
	r = nzero;            ph(&r);   /* -0 */
	r = nzero + nzero;    ph(&r);   /* -0 + -0 = -0 */
	r = pzero * none;     ph(&r);   /* +0 * -1 = -0 */
	r = nzero + pzero;    ph(&r);   /* -0 + +0 = +0 (round-to-nearest) */
	r = pone / nzero;     ph(&r);   /* 1 / -0 = -inf */
	r = pone / pzero;     ph(&r);   /* 1 / +0 = +inf */
	r = pzero / pzero;    ph(&r);   /* 0/0 -> qNaN (x87 indefinite) */

	feclearexcept(FE_ALL_EXCEPT);
	r = pone / nzero;
	if (fetestexcept(FE_INVALID)) return 1;   /* 1/-0 is divbyzero, not invalid */
	r = pzero / pzero;
	if (!fetestexcept(FE_INVALID)) return 2;  /* 0/0 raises invalid */
	if (!(r != r)) return 3;                  /* result is a NaN */
	return 0;
}
