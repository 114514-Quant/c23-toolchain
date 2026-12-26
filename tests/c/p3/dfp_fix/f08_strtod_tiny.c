// MODE: run
// ORACLE: none
// FIX-P2-MAN107: decimal string conversion of values far below the smallest
// subnormal (input exponent below -32767) no longer overflows the runtime bignum
// (it crashed).  Such a value is nonzero and below half of the smallest quantum:
// it rounds to +-0 with ERANGE, or to the smallest subnormal under a rounding
// mode away from zero, exactly like a value just below the subnormal range.
// FEATURES: lang.c23.decimal-float lib.dfp.runtime
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void show(const char *s)
{
	char *end;
	unsigned char b[16];
	errno = 0;
	_Decimal32 a = strtod32(s, &end);
	int e32 = errno;
	errno = 0;
	_Decimal64 x = strtod64(s, 0);
	int e64 = errno;
	errno = 0;
	_Decimal128 y = strtod128(s, 0);
	int e128 = errno;
	printf("%-14s end+%d |", s, (int)(end - s));
	memcpy(b, &a, 4);
	for (int i = 3; i >= 0; i--) printf("%02x", b[i]);
	memcpy(b, &x, 8);
	printf(" ");
	for (int i = 7; i >= 0; i--) printf("%02x", b[i]);
	memcpy(b, &y, 16);
	printf(" ");
	for (int i = 15; i >= 0; i--) printf("%02x", b[i]);
	printf(" | erange %d %d %d\n", e32 == ERANGE, e64 == ERANGE, e128 == ERANGE);
}

int main(void)
{
	static const char *const in[] = { "1e-32768", "-1e-40000", "123456e-99999", "1e-7000", "0.5e-6176", "1e-6177" };
	for (int m = 0; m < 3; m++) {
		static const int modes[3] = { FE_DEC_TONEAREST, FE_DEC_UPWARD, FE_DEC_TOWARDZERO };
		fe_dec_setround(modes[m]);
		printf("mode %d\n", m);
		for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++)
			show(in[i]);
	}
	return 0;
}
