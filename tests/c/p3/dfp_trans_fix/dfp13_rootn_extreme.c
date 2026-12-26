/* rootn with extreme integer exponents (the exponent is a long
long; values beyond 32 bits used to be truncated at the call
site). */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_rootn[] = {
	"27|-2147483648", "8|2147483647", "2|-2147483648",
	"10|2147483647", "4|2147483647", "27|2147483647",
	"8|-2147483648", "1000000|-2147483648", "-1|2147483647",
	"2|2147483647", "2|5000000000", "8|-5000000000",
	"27|5000000000", "4|5000000000", "-1|5000000001",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_rootn / sizeof a_rootn[0]; i++) {
		CASEN_32(rootn, a_rootn[i]);
		CASEN_64(rootn, a_rootn[i]);
		CASEN_128(rootn, a_rootn[i]);
	}
	return 0;
}
