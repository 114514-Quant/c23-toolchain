// FEATURES: decimal arithmetic that rounds (round-half-even to the width's
// FEATURES: precision): 1/3, 2/3, and precision-truncating sums.
// MODE: run
// ORACLE: gcc
#include "dfp_front_show.h"

int main(void)
{
	_Decimal32 a = 1.0df / 3.0df;	/* 0.3333333 */
	_Decimal32 b = 2.0df / 3.0df;	/* 0.6666667 */
	_Decimal64 c = 2.0dd / 3.0dd;	/* 0.6666666666666667 */
	_Decimal128 d = 2.0dl / 3.0dl;	/* 0.6666666666666666666666666666666667 */

	show32("1/3", a);
	show32("2/3", b);
	show64("2/3_64", c);
	show128("2/3_128", d);
	show32("sum", 1.0df / 3.0df + 2.0df / 3.0df);	/* 1.000000 */
	return 0;
}
