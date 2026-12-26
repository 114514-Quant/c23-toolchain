// FEATURES: lang.lex.float-dec
// ORACLE: gcc
/* PH3-DFP-LITERAL (ELEC-676): all three decimal widths in one program,
 * the same mathematical value in each width, plus the all-uppercase
 * suffix spellings DF/DD/DL (legal; mixed case is not). */
#include <string.h>
#include "dfp_show.h"

int main(void)
{
	show32("one-df", 1.0df);
	show64("one-dd", 1.0dd);
	show128("one-dl", 1.0dl);
	show32("quarter-DF", 0.25DF);
	show64("quarter-DD", 0.25DD);
	show128("quarter-DL", 0.25DL);
	show32("max-df", 9.999999e96df);
	show64("max-dd", 9.999999999999999e384dd);
	show128("max-dl", 9.999999999999999999999999999999999e6144dl);
	return 0;
}
