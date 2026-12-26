// PH3-DFP-FRONT: decimal floating values passed by value to functions
// (psABI: d32/d64 in one xmm, d128 in one xmm via movapd) and returned.
#include <stdio.h>
#include "dfp_front_show.h"

static _Decimal32 f32(_Decimal32 a, _Decimal32 b) { return a + b; }
static _Decimal64 f64(_Decimal64 a, _Decimal64 b) { return a * b; }
static _Decimal128 f128(_Decimal128 a, _Decimal128 b) { return a - b; }

int main(void)
{
	show32("f32", f32(1.5df, 2.5df));		/* 4.0 */
	show64("f64", f64(1.5dd, 2.5dd));		/* 3.75 */
	show128("f128", f128(2.5dl, 0.5dl));	/* 2.0 */
	return 0;
}
