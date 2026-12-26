// MODE: run
// ORACLE: gcc
// PH3-DFP-FRONT: _Decimal32 constant folding in static initializers —
// the folded object representation must be bit-exact against GCC's BID.
#include "dfp_front_show.h"

static _Decimal32 s1 = 1.5df + 2.5df;	/* 4.0 */
static _Decimal32 s2 = 7.5df / 2.5df;	/* 3 */
static _Decimal32 s3 = 1.5df * 2.5df;	/* 3.75 */
static _Decimal32 s4 = 2.5df - 1.5df;	/* 1.0 */
static _Decimal32 s5 = -1.5df - 2.5df;	/* -4.0 */

int main(void)
{
	show32("s1", s1);
	show32("s2", s2);
	show32("s3", s3);
	show32("s4", s4);
	show32("s5", s5);
	return 0;
}
