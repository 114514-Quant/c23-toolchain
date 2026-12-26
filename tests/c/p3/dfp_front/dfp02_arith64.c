// FEATURES: lang.c23.decimal-float lang.expr.arith
// MODE: run
// ORACLE: gcc
// PH3-DFP-FRONT: _Decimal64 runtime arithmetic on variables.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal64 a = 1.5dd, b = 2.5dd;

	show64("a+b", a + b);		/* 4.0 */
	show64("a-b", a - b);		/* -1.0 */
	show64("a*b", a * b);		/* 3.75 */
	show64("b/a", b / a);		/* 1.666666666666667 */
	show64("7.5/2.5", 7.5dd / 2.5dd);	/* 3 */
	show64("-a-b", -a - b);		/* -4.0 */
	return 0;
}
