// PH3-DFP-FRONT: ++/-- on _Decimal128.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal128 a = 0.125dl;

	show128("a++", a++);
	show128("a", a);
	show128("++a", ++a);
	show128("a--", a--);
	show128("--a", --a);
	return 0;
}
