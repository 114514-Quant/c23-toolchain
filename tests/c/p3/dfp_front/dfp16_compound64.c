// PH3-DFP-FRONT: compound assignment on _Decimal64.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal64 a = 1.5dd;

	a += 2.5dd;
	show64("a+=2.5", a);
	a -= 0.5dd;
	show64("a-=0.5", a);
	a *= 2.0dd;
	show64("a*=2", a);
	a /= 4.0dd;
	show64("a/=4", a);
	return 0;
}
