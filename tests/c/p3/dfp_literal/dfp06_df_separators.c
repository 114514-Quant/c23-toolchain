// FEATURES: lang.lex.float-dec
// ORACLE: gcc
/* PH3-DFP-LITERAL (ELEC-676): digit separators in decimal floating
 * constants of all three widths.  Separators are pure spelling: the
 * encoded value must equal the same number written without them. */
#include <string.h>
#include "dfp_show.h"

int main(void)
{
	show32("1'000.0df", 1'000.0df);
	show32("1'0'0.0df", 1'0'0.0df);
	show32("0.000'1df", 0.000'1df);
	show32("1'0e2df", 1'0e2df);
	show64("12'345.6dd", 12'345.6dd);
	show64("1'234'567e-3dd", 1'234'567e-3dd);
	show128("123'456.75dl", 123'456.75dl);
	return 0;
}
