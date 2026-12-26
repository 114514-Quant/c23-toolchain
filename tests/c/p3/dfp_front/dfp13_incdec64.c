// PH3-DFP-FRONT: ++/-- on _Decimal64.
#include "dfp_front_show.h"

int main(void)
{
	_Decimal64 a = 0.75dd;

	show64("a++", a++);
	show64("a", a);
	show64("++a", ++a);
	show64("a--", a--);
	show64("--a", --a);
	return 0;
}
