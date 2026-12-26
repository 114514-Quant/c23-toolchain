// PH3-DFP-FRONT: mixed-width decimal operations take the greater rank
// (C23 6.3.1.8): d32+d64 -> d64, d64+d128 -> d128.
#include <stdio.h>
#include "dfp_front_show.h"

int main(void)
{
	_Decimal32 a = 1.5df;
	_Decimal64 b = 2.5dd;
	_Decimal128 c = 0.125dl;

	_Decimal64 ab = a + b;		/* 4.0, rank d64 */
	_Decimal128 bc = b + c;		/* 2.625, rank d128 */
	_Decimal128 ac = a * c;		/* 0.1875, rank d128 */

	show64("ab", ab);
	show128("bc", bc);
	show128("ac", ac);
	printf("%d\n", a < b);		/* comparison in d64 */
	return 0;
}
