// PH3-DFP-FRONT: ++/-- on _Decimal32 (prefix and postfix).
#include "dfp_front_show.h"

int main(void)
{
	_Decimal32 a = 1.5df;

	show32("a++", a++);		/* 1.5, then 2.5 */
	show32("a", a);
	show32("++a", ++a);		/* 3.5 */
	show32("a--", a--);		/* 3.5, then 2.5 */
	show32("--a", --a);		/* 1.5 */
	return 0;
}
