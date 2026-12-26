// FEATURES: lang.lex.float-dec
// ORACLE: gcc
/* PH3-DFP-LITERAL (ELEC-676): _Decimal128 literal object representations.
 * 16-byte object dumps: small and large coefficients, quantum-exponent
 * extremes, overflow to +inf, underflow to +0. */
#include <stdio.h>
#include <string.h>
#include "dfp_show.h"

int main(void)
{
	show128("0.0dl", 0.0dl);
	show128("1.0dl", 1.0dl);
	show128("1.00dl", 1.00dl);
	show128("1.5dl", 1.5dl);
	show128("1e-6176dl", 1e-6176dl);
	show128("1e-6177dl", 1e-6177dl);
	show128("1e6144dl", 1e6144dl);
	show128("1e6145dl", 1e6145dl);
	show128("1234567890123456789012345678901234e0dl",
		1234567890123456789012345678901234e0dl);
	show128("9999999999999999999999999999999999e6111dl",
		9999999999999999999999999999999999e6111dl);
	return 0;
}
