// PH3-DFP-FRONT: integer <-> decimal conversions for all three widths.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal32 d32 = 42.5df;
	_Decimal64 d64 = -7.5dd;
	_Decimal128 d128 = 100.25dl;

	printf("%d %d %d\n", (int)d32, (int)d64, (int)d128);
	printf("%d %d\n", (long)d128, (int)(_Decimal32)25);
	_Decimal32 from_i = 25;
	_Decimal64 from_neg = -13;
	_Decimal128 from_big = 123456789;
	show32("from_i", from_i);	/* 25 */
	show64("from_neg", from_neg);	/* -13 */
	show128("from_big", from_big);	/* 123456789 */
	return 0;
}
