// PH3: compound assignment on _Decimal128.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal128 a = 1.5dl;

	a += 2.5dl;
	show128("a+=2.5", a);
	a -= 0.5dl;
	show128("a-=0.5", a);
	a *= 2.0dl;
	show128("a*=2", a);
	a /= 4.0dl;
	show128("a/=4", a);
	return 0;
}
