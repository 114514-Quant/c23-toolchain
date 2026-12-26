// MODE: run
// ORACLE: gcc
// FIX-P2-MAN103: in `c ? <arithmetic> : 0` the literal 0 is an ordinary arithmetic operand
// (§6.5.15p5), not a null pointer constant. c23cc used to reject the float/double/_Decimal32/
// _Decimal64 cases at -O0 ("float operand of non-float value") and miscompile _Decimal128.
// Expected output: gcc 13 -O0 and -O2 (identical).
// FEATURES: lang.expr.conditional lang.c23.decimal-float
#include <complex.h>
#include <stdio.h>
#include <string.h>

static void hex(const void *p, int n)
{
	const unsigned char *b = p;
	for (int i = n - 1; i >= 0; i--)
		printf("%02x", b[i]);
}

static float ff(int c) { return c ? 1.5f : 0; }
static double fd(int c) { return c ? 0 : 2.25; }
static long double fl(int c) { return c ? 3.5L : 0L; }
static _Decimal32 d32(int c) { return c ? 1.5DF : 0; }
static _Decimal64 d64(int c) { return c ? 0 : 2.5DD; }
static _Decimal128 d128(int c) { return c ? 7.5DL : 0; }
static double complex fz(int c) { return c ? 1.0 + 2.0 * I : 0; }
static unsigned long fu(int c) { return c ? 9UL : 0; }
static const char *fp(int c) { return c ? "ptr" : 0; }

int main(int argc, char **argv)
{
	(void)argv;
	for (int i = 0; i <= 1; i++) {
		int k = i + argc - 1;	/* run-time value, not folded */
		_Decimal32 a = d32(k);
		_Decimal64 b = d64(k);
		_Decimal128 x = d128(k);
		double complex z = fz(k);
		printf("%d: %g %g %Lg ", k, (double)ff(k), fd(k), fl(k));
		hex(&a, 4);
		printf(" ");
		hex(&b, 8);
		printf(" ");
		hex(&x, 16);
		printf(" %g%+gi %lu %s\n", creal(z), cimag(z), fu(k), fp(k) ? fp(k) : "(null)");
		double v = k > 0 ? 0.5 : 0;
		_Decimal64 w = k > 0 ? 0 : 4.75DD;
		_Decimal128 y = k > 0 ? 0L : 1.25DL;
		hex(&w, 8);
		printf(" ");
		hex(&y, 16);
		printf(" %g\n", v);
	}
	return 0;
}
