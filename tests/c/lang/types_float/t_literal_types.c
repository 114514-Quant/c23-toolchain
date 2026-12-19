// FEATURES: lang.lex.float-dec lang.lex.float-hex lang.lex.float-suffix
// MODE: compile
// floating literal types and values in constant expressions
#include <stdio.h>

_Static_assert(_Generic(1.5, double: 1, default: 0) == 1, "unsuffixed literal is double");
_Static_assert(_Generic(1.5f, float: 1, double: 2, default: 0) == 1, "f suffix is float");
_Static_assert(_Generic(1.5L, long double: 1, double: 2, default: 0) == 1, "long double suffix");
_Static_assert(_Generic(0x1p0, double: 1, default: 0) == 1, "hex literal is double");
_Static_assert(_Generic(0x1p4f, float: 1, default: 0) == 1, "hex float with f suffix");
_Static_assert(_Generic(0x1p4L, long double: 1, default: 0) == 1, "hex literal with L suffix");
_Static_assert(1 == 1, "sanity");
_Static_assert((int)1. == 1, "trailing dot");
_Static_assert((int).5 == 0, "leading dot");
_Static_assert((int)1e3 == 1000, "exponent");
_Static_assert((int)1E-3 == 0, "capital E");
_Static_assert((int)1.5 == 1, "decimal literal");
_Static_assert((int)1.5f == 1, "float literal");
_Static_assert((int)2.5L == 2, "long double literal");
_Static_assert((int)0x1p0 == 1, "hex float");
_Static_assert((int)0x1.8p3 == 12, "hex fraction");
_Static_assert((int)0x1p-1 == 0, "hex negative exponent");
_Static_assert((int)0x1p4f == 16, "hex float with f suffix");
_Static_assert((int)0x1p4L == 16, "hex float with L suffix");

int main(void) { return 0; }
