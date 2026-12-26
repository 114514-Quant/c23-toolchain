/* rootn special values (C23 F.10.4.10): poles at +-0, domain
errors for even n and negative x, n == 0. */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_rootn[] = {
	"0|-1", "0|-2", "-0|-1",
	"-0|-2", "0|0", "5|0",
	"0|2", "-0|2", "0|3",
	"0|1", "-0|1", "inf|-1",
	"-inf|-1", "-inf|-2", "inf|2",
	"inf|3", "-8|3", "-8|-3",
	"-27|-3", "-1|-3", "-1|-2",
	"1|-5", "nan|-1", "nan|2",
	"25|2",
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
