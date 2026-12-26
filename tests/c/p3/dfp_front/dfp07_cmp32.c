// MODE: run
// ORACLE: gcc
// PH3-DFP-FRONT: _Decimal32 comparisons (quiet, via __c23_bid32_cmp_quiet).
#include "dfp_front_show.h"

int main(void)
{
	_Decimal32 a = 1.5df, b = 2.5df, c = 1.5df;

	printf("%d %d %d %d %d %d\n", a < b, a <= b, a > b, a >= b, a == b, a != b);
	printf("%d %d %d %d %d %d\n", c < a, c <= a, c > a, c >= a, c == a, c != a);
	printf("%d %d\n", a < 2, b > 2);	/* integer operand converts */
	return 0;
}
