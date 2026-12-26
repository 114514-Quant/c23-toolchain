// PH3-DFP-FRONT: int->decimal casts folded in static initializers.
#include "dfp_front_show.h"

static _Decimal32 s1 = (_Decimal32)7;
static _Decimal64 s2 = (_Decimal64)(-3);
static _Decimal128 s3 = (_Decimal128)123456789;
static _Decimal32 s4 = 7;	/* implicit conversion */
static _Decimal64 s5 = -3;

int main(void)
{
	show32("s1", s1);
	show64("s2", s2);
	show128("s3", s3);
	show32("s4", s4);
	show64("s5", s5);
	return 0;
}
