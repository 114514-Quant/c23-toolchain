// PH3-DFP-FRONT: _Decimal64 comparisons; equal values with different
// quanta (1.0 vs 1.00) compare equal.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal64 a = 1.5dd, b = 2.5dd, c = 1.0dd, d = 1.00dd;

	printf("%d %d %d %d %d %d\n", a < b, a <= b, a > b, a >= b, a == b, a != b);
	printf("%d %d\n", c == d, c != d);
	printf("%d %d\n", c < d + 0.01dd, d > c);
	return 0;
}
