// MODE: run
// ORACLE: gcc
// PH3-DFP-FRONT: _Decimal64 constant folding in static initializers.
#include "dfp_front_show.h"

static _Decimal64 s1 = 1.5dd + 2.5dd;	/* 4.0 */
static _Decimal64 s2 = 7.5dd / 2.5dd;	/* 3 */
static _Decimal64 s3 = 1.5dd * 2.5dd;	/* 3.75 */
static _Decimal64 s4 = 2.5dd - 1.5dd;	/* 1.0 */
static _Decimal64 s5 = -1.5dd - 2.5dd;	/* -4.0 */

int main(void)
{
	show64("s1", s1);
	show64("s2", s2);
	show64("s3", s3);
	show64("s4", s4);
	show64("s5", s5);
	return 0;
}
