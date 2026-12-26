// PH3-DFP-FRONT: unary minus/plus on decimal values, including -0.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal32 a = 1.5df, z = 0.0df;
	_Decimal64 b = 2.5dd;
	_Decimal128 c = 3.5dl;

	show32("-a", -a);		/* -1.5 */
	show32("-z", -z);		/* -0.0 */
	show32("+a", +a);		/* 1.5 */
	show64("-b", -b);
	show128("-c", -c);
	show32("-(-a)", -(-a));	/* 1.5 */
	return 0;
}
