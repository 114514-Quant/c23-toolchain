// PH3: decimal operands in boolean contexts: !, &&, ||, ?: (nonzero true).
#include "dfp_front_show.h"

int main(void)
{
	_Decimal32 z = 0.0df, n = 1.5df;

	printf("%d %d\n", !z, !n);
	printf("%d %d\n", z && n, n && n);
	printf("%d %d\n", z || n, z || z);
	printf("%d\n", n ? 10 : 20);
	printf("%d\n", z ? 10 : 20);
	return 0;
}
