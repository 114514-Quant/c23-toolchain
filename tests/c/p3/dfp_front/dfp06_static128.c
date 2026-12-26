// MODE: run
// ORACLE: gcc
// PH3-DFP-FRONT: _Decimal128 constant folding in static initializers.
#include "dfp_front_show.h"

static _Decimal128 s1 = 1.5dl + 2.5dl;	/* 4.0 */
static _Decimal128 s2 = 7.5dl / 2.5dl;	/* 3 */
static _Decimal128 s3 = 1.5dl * 2.5dl;	/* 3.75 */
static _Decimal128 s4 = 2.5dl - 1.5dl;	/* 1.0 */
static _Decimal128 s5 = -1.5dl - 2.5dl;	/* -4.0 */

int main(void)
{
	show128("s1", s1);
	show128("s2", s2);
	show128("s3", s3);
	show128("s4", s4);
	show128("s5", s5);
	return 0;
}
