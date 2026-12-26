/* AF-LDBL: signalling NaN handling for long double on the x87.
 * A sNaN operand of an arithmetic operation must be quieted and raise
 * FE_INVALID (IEEE 754 6.2, C23 F.7); a quiet NaN must propagate without
 * raising anything.  The sNaN is built from the binary80 sNaN pattern
 * 0x7fff4000000000000000 (integer bit clear, one mantissa bit set).
 * On the x87 the quieted result is the QNaN floating-point indefinite
 * 0xffffc000000000000000 (sign 1, fraction 011..00 — Intel SDM Vol. 1
 * Table 4.3), which is what gcc + glibc produce with the same instruction.
 */
#include <fenv.h>
#include <stdio.h>
#include <string.h>
// FEATURES: libc.fenv.fetestexcept libc.fenv.feclearexcept libc.fenv.FE_INVALID libc.fenv.FE_ALL_EXCEPT
// MODE: run
// EXIT: 0
// ORACLE: gcc
volatile long double one = 1.0L;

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
	volatile long double snan, r;
	unsigned short se = 0x7fff;
	unsigned long long mant = 0x4000000000000000ull;

	memcpy(&snan, &mant, 8);
	memcpy((unsigned char *)&snan + 8, &se, 2);
	ph(&snan);                                /* 7fff4000000000000000 */

	feclearexcept(FE_ALL_EXCEPT);
	r = snan + one;                           /* quiets the sNaN */
	if (!fetestexcept(FE_INVALID)) return 1;
	if (!(r != r)) return 2;                  /* result is a NaN */
	ph(&r);                                   /* x87 QNaN indefinite */

	feclearexcept(FE_ALL_EXCEPT);
	r = r + one;                              /* qNaN propagates quietly */
	if (fetestexcept(FE_ALL_EXCEPT)) return 3;
	if (!(r != r)) return 4;
	return 0;
}
