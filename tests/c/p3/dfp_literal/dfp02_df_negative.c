// FEATURES: lang.lex.float-dec
// ORACLE: gcc
/* PH3-DFP-LITERAL (ELEC-676): negative _Decimal32 literals.
 * Sign bit placement, negative zero with preserved quantum, negative
 * overflow to -inf, negative underflow to -0. */
#include <stdio.h>
#include <string.h>
#include "dfp_show.h"

int main(void)
{
	show32("-0.0df", -0.0df);
	show32("-1.0df", -1.0df);
	show32("-1.00df", -1.00df);
	show32("-1.5df", -1.5df);
	show32("-0.10df", -0.10df);
	show32("-100.0df", -100.0df);
	show32("-1.234567e-90df", -1.234567e-90df);
	show32("-1e-101df", -1e-101df);
	show32("-1e-102df", -1e-102df);
	show32("-1e96df", -1e96df);
	show32("-9.999999e96df", -9.999999e96df);
	show32("-1e97df", -1e97df);
	show32("-1234567e-3df", -1234567e-3df);
	show32("-1234568e1df", -1234568e1df);
	return 0;
}
