// FEATURES: lang.lex.float-dec
// ORACLE: gcc
/* PH3-DFP-LITERAL (ELEC-676): _Decimal32 literal object representations.
 * Exact small-coefficient encodings, trailing-zero quantum preservation
 * (1.0 / 1.00 / 1.000 differ), digit separators, exponent forms. */
#include <stdio.h>
#include <string.h>
#include "dfp_show.h"

int main(void)
{
	show32("0.0df", 0.0df);
	show32("1.0df", 1.0df);
	show32("1.00df", 1.00df);
	show32("1.000df", 1.000df);
	show32("1.5df", 1.5df);
	show32("2.5df", 2.5df);
	show32("0.5df", 0.5df);
	show32("7.5df", 7.5df);
	show32("0.10df", 0.10df);
	show32("100.0df", 100.0df);
	show32("1e6df", 1e6df);
	show32("1e-96df", 1e-96df);
	show32("1e-95df", 1e-95df);
	show32("1.234567e-90df", 1.234567e-90df);
	show32("1e-101df", 1e-101df);
	show32("1e-102df", 1e-102df);
	show32("5e-102df", 5e-102df);
	show32("1e96df", 1e96df);
	show32("9.999999e96df", 9.999999e96df);
	show32("1'000.0df", 1'000.0df);
	show32("12'345.6df", 12'345.6df);
	show32("1234567e-3df", 1234567e-3df);
	show32("1234568e1df", 1234568e1df);
	show32("9999999e90df", 9999999e90df);
	return 0;
}
