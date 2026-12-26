// MODE: compile
// ORACLE: none
// CFLAGS: -Wformat
// DIAG: warning: format '%Df' expects argument of type '_Decimal64', but argument 2 has type 'double'
// DIAG: warning: format '%Hf' expects argument of type '_Decimal32', but argument 2 has type '_Decimal64'
// DIAG: warning: format '%DDg' expects argument of type '_Decimal128', but argument 2 has type 'long double'
// DIAG: warning: format '%f' expects argument of type 'double', but argument 2 has type '_Decimal64'
// DIAG: warning: format '%Df' expects argument of type '_Decimal64 \*', but argument 2 has type 'double \*'
// FIX-P2-MAN103: argument checking of the decimal length modifiers; decimal arguments are not
// default-promoted, so %H wants exactly _Decimal32 (GCC 13 gives the same messages).
// FEATURES: lang.diag.format lang.c23.decimal-float
#include <stdio.h>

void f(double d, _Decimal64 b, long double ld, double *pd)
{
	printf("%Df\n", d);
	printf("%Hf\n", b);
	printf("%DDg\n", ld);
	printf("%f\n", b);
	scanf("%Df", pd);
}
