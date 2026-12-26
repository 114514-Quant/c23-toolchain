// PH3-DFP-FRONT: decimal floating members in aggregates, static and
// dynamic initialization.
#include "dfp_front_show.h"

struct pair {
	_Decimal32 a;
	_Decimal64 b;
};

static struct pair p1 = { 1.5df, 2.5dd };
static _Decimal32 arr[3] = { 0.5df, 1.5df, 2.5df };

int main(void)
{
	struct pair p2 = { 3.5df, 4.5dd };
	_Decimal32 loc[2] = { 7.5df, 8.5df };

	show32("p1.a", p1.a);
	show64("p1.b", p1.b);
	show32("p2.a", p2.a);
	show64("p2.b", p2.b);
	show32("arr0", arr[0]);
	show32("arr1", arr[1]);
	show32("arr2", arr[2]);
	show32("loc0", loc[0]);
	show32("loc1", loc[1]);
	return 0;
}
