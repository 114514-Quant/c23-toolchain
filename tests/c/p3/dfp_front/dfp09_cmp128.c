// PH3-DFP-FRONT: _Decimal128 comparisons.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal128 a = 1.5dl, b = 2.5dl, c = 1.5dl;

	printf("%d %d %d %d %d %d\n", a < b, a <= b, a > b, a >= b, a == b, a != b);
	printf("%d %d %d %d %d %d\n", c < a, c <= a, c > a, c >= a, c == a, c != a);
	printf("%d %d\n", a < 2, b > 2);
	return 0;
}
