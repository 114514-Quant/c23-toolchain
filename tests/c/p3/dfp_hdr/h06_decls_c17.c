// MODE: compile
// ORACLE: none
// CFLAGS: -std=c17
// FIX-P2-MAN102: the decimal header parts also parse in a pre-C23 dialect
// (no `bool` keyword).
// FEATURES: lang.c23.decimal-float lib.math.decl
#include <float.h>
#include <math.h>
#include <stdlib.h>

int f(_Decimal64 x) { return samequantumd64(x, x) + (fpclassify(x) == FP_NAN) + DEC64_MANT_DIG; }
