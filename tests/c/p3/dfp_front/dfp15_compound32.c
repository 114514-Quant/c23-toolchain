// PH3-DFP-FRONT: compound assignment on _Decimal32.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal32 a = 1.5df;

	a += 2.5df;		/* 4.0 */
	show32("a+=2.5", a);
	a -= 0.5df;		/* 3.5 */
	show32("a-=0.5", a);
	a *= 2.0df;		/* 7.0 */
	show32("a*=2", a);
	a /= 4.0df;		/* 1.75 */
	show32("a/=4", a);
	return 0;
}
