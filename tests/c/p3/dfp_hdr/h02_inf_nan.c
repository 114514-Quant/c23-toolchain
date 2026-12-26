// FIX-P2-MAN102: decimal infinity / NaN constants (<float.h>, <math.h>) and the
// __builtin_infdN / __builtin_nandN / __builtin_nansdN builtins (BID encodings).
// FEATURES: lang.c23.decimal-float lib.math.constants
#include <float.h>
#include <math.h>
#include "dfp_hdr_show.h"

static _Decimal64 s64 = DEC64_SNAN;	/* constant expressions: static initializers */
static _Decimal128 h128 = HUGE_VAL_D128;

int main(void)
{
	SHOW(DEC_INFINITY); SHOW(DEC_NAN);
	SHOW(HUGE_VAL_D32); SHOW(HUGE_VAL_D64); SHOW(HUGE_VAL_D128);
	SHOW(DEC32_SNAN); SHOW(DEC64_SNAN); SHOW(DEC128_SNAN);
	SHOW(__builtin_nand64("")); SHOW(__builtin_nand128("0x12"));
	SHOW(-DEC_INFINITY);
	SHOW(s64); SHOW(h128);
	printf("%d %d %d\n", (int)sizeof(DEC_INFINITY), (int)sizeof(HUGE_VAL_D64), (int)sizeof(DEC128_SNAN));
	return 0;
}
