// FEATURES: lang.c23.decimal-float lang.expr.arith
// MODE: run
// ORACLE: gcc
// PH3-DFP-FRONT: _Decimal128 runtime arithmetic on variables.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal128 a = 1.5dl, b = 2.5dl;

	show128("a+b", a + b);		/* 4.0 */
	show128("a-b", a - b);		/* -1.0 */
	show128("a*b", a * b);		/* 3.75 */
	show128("b/a", b / a);		/* 1.666666666666666666666666666666667 */
	show128("7.5/2.5", 7.5dl / 2.5dl);	/* 3 */
	show128("-a-b", -a - b);	/* -4.0 */
	return 0;
}
