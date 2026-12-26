// FEATURES: lang.lex.float-dec
// ORACLE: gcc
/* PH3-DFP-LITERAL (ELEC-676): _Decimal64 literal object representations.
 * Basic small-coefficient encodings, quantum-exponent extremes, exact
 * 16-digit coefficients. */
#include <stdio.h>
#include <string.h>
#include "dfp_show.h"

int main(void)
{
	show64("0.0dd", 0.0dd);
	show64("1.0dd", 1.0dd);
	show64("1.00dd", 1.00dd);
	show64("1.000dd", 1.000dd);
	show64("1.5dd", 1.5dd);
	show64("100.0dd", 100.0dd);
	show64("1e300dd", 1e300dd);
	show64("1e-300dd", 1e-300dd);
	show64("1e-398dd", 1e-398dd);
	show64("1e-399dd", 1e-399dd);
	show64("5e-399dd", 5e-399dd);
	show64("1e384dd", 1e384dd);
	show64("1e385dd", 1e385dd);
	show64("1234567890123456e1dd", 1234567890123456e1dd);
	show64("9999999999999999e0dd", 9999999999999999e0dd);
	return 0;
}
