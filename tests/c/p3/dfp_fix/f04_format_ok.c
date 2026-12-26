// MODE: compile
// ORACLE: none
// CFLAGS: -Wformat
// NODIAG: warning
// NODIAG: error
// FIX-P2-MAN103: -Wformat accepts the decimal length modifiers H, D and DD (C23 7.23.6.1p7,
// 7.23.6.2p11) with the matching _Decimal32/_Decimal64/_Decimal128 arguments, and strftime's
// %H/%D conversions are still conversions.
// FEATURES: lang.diag.format lang.c23.decimal-float
#include <stdio.h>
#include <time.h>
#include <wchar.h>

int f(_Decimal32 a, _Decimal64 b, _Decimal128 c, char *buf, size_t n, const struct tm *tm)
{
	int r = printf("%Hf %Dg %DDe %Da %.3Hf %+10.2DDf\n", a, b, c, b, a, c);
	r += snprintf(buf, n, "%DG|%HE", b, a);
	r += fprintf(stderr, "%DDa\n", c);
	r += wprintf(L"%Df %Hg\n", b, a);
	r += scanf("%Hf %Df %DDf %Hg", &a, &b, &c, &a);
	r += (int)strftime(buf, n, "%H:%M %D", tm);
	return r;
}
