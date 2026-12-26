// FIX-P2-MAN102: <float.h> decimal limits (C23 5.2.4.2.3), encodings shown as BID bit patterns.
// FEATURES: lang.c23.decimal-float lib.float.limits
#include <float.h>
#include "dfp_hdr_show.h"

int main(void)
{
	printf("%d %d %d\n", DEC32_MANT_DIG, DEC64_MANT_DIG, DEC128_MANT_DIG);
	printf("%d %d %d\n", DEC32_MIN_EXP, DEC64_MIN_EXP, DEC128_MIN_EXP);
	printf("%d %d %d\n", DEC32_MAX_EXP, DEC64_MAX_EXP, DEC128_MAX_EXP);
	SHOW(DEC32_MAX); SHOW(DEC32_MIN); SHOW(DEC32_EPSILON); SHOW(DEC32_TRUE_MIN);
	SHOW(DEC64_MAX); SHOW(DEC64_MIN); SHOW(DEC64_EPSILON); SHOW(DEC64_TRUE_MIN);
	SHOW(DEC128_MAX); SHOW(DEC128_MIN); SHOW(DEC128_EPSILON); SHOW(DEC128_TRUE_MIN);
	return 0;
}
