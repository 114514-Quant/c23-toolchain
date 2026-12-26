// PH3-DFP-FRONT: width conversions d32<->d64<->d128 (exact widening,
// round-half-even narrowing).
#include "dfp_front_show.h"

int main(void)
{
	_Decimal32 a = 1.5df;
	_Decimal64 b = a;			/* 1.5 exact */
	_Decimal128 c = b;			/* 1.5 exact */
	_Decimal64 d = 1.2345678dd;	/* 8 digits */
	_Decimal32 e = d;			/* rounds to 7 digits: 1.234568 */

	show64("b", b);
	show128("c", c);
	show32("e", e);
	show128("wide", (_Decimal128)1.25df);
	show32("narrow", (_Decimal32)1.0000001dd);
	return 0;
}
