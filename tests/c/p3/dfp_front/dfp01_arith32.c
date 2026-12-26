// FEATURES: lang.type.decimal lang.exp.arith
// MODE: run
// ORACLE: gcc
// PH3-DFP-FRONT: _Decimal32 runtime arithmetic (+ - * /) on variables.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal32 a = 1.5df, b = 2.5df;

	show32("a+b", a + b);		/* 4.0 */
	show32("a-b", a - b);		/* -1.0 */
	show32("a*b", a * b);		/* 3.75 */
	show32("b/a", b / a);		/* 1.666667 */
	show32("7.5/2.5", 7.5df / 2.5df);	/* 3 */
	show32("-a-b", -a - b);		/* -4.0 */
	return 0;
}
