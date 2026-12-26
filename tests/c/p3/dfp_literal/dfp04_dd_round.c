// FEATURES: lang.lex.float-dec
// ORACLE: gcc
/* PH3-DFP-LITERAL (ELEC-676): _Decimal64 rounding corners.
 * 17-digit values rounded to 16 (half-even), subnormal inexactness,
 * overflow to +inf, and the same with the sign bit set. */
#include <stdio.h>
#include <string.h>
#include "dfp_show.h"

int main(void)
{
	show64("99999999999999999e0dd", 99999999999999999e0dd);
	show64("9.999999999999999e384dd", 9.999999999999999e384dd);
	show64("1.0000000000000002e-390dd", 1.0000000000000002e-390dd);
	show64("-99999999999999999e0dd", -99999999999999999e0dd);
	show64("-9.999999999999999e384dd", -9.999999999999999e384dd);
	show64("-1.0000000000000002e-390dd", -1.0000000000000002e-390dd);
	return 0;
}
