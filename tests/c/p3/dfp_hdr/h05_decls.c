// MODE: compile
// ORACLE: none
// FIX-P2-MAN102: the decimal declarations of <math.h>, <stdlib.h>, <wchar.h> and
// <fenv.h> parse, and the classification macros select the decimal helpers.
// FEATURES: lang.c23.decimal-float lib.math.decl
#include <fenv.h>
#include <math.h>
#include <stdlib.h>
#include <wchar.h>

int use(_Decimal32 a, _Decimal64 b, _Decimal128 c, double d)
{
	_Decimal32_t t = a;
	_Decimal64_t u = b;
	int r = fpclassify(a) + fpclassify(b) + fpclassify(c) + fpclassify(d) + fpclassify(1);
	r += signbit(a) + isnan(b) + isinf(c) + isfinite(d) + issignaling(a) + iscanonical(c);
	r += isunordered(a, b) + iseqsig(c, c) + isgreater(a, a) + isunordered(d, d);
	(void)t; (void)u;
	(void)(_Decimal32 (*)(_Decimal32))fabsd32;
	(void)(_Decimal64 (*)(_Decimal64, _Decimal64))quantized64;
	(void)(_Decimal128 (*)(const char *restrict, char **restrict))strtod128;
	(void)(_Decimal64 (*)(const wchar_t *restrict, wchar_t **restrict))wcstod64;
	(void)(_Decimal32 (*)(_Decimal64, _Decimal64))d32addd64;
	(void)(int (*)(int))fe_dec_setround;
	return r;
}
