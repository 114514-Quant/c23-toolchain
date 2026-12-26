// PH3: _Generic distinguishes all three decimal widths from each other
// and from double.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal32 a = 0;
	_Decimal64 b = 0;
	_Decimal128 c = 0;
	double d = 0;

	printf("%d %d %d %d\n",
	       _Generic(a, _Decimal32: 1, _Decimal64: 2, _Decimal128: 3, double: 4, default: 0),
	       _Generic(b, _Decimal32: 1, _Decimal64: 2, _Decimal128: 3, double: 4, default: 0),
	       _Generic(c, _Decimal32: 1, _Decimal64: 2, _Decimal128: 3, double: 4, default: 0),
	       _Generic(d, _Decimal32: 1, _Decimal64: 2, _Decimal128: 3, double: 4, default: 0));
	printf("%d\n",
	       _Generic(1.5df + 2.5df, _Decimal32: 1, _Decimal64: 2, _Decimal128: 3, default: 0));
	return 0;
}
