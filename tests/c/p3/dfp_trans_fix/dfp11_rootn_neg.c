/* rootn with negative n: reciprocal roots (ELEC-762 bug 2 -- used
to return +-1 because the negative exponent wrapped around). */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_rootn[] = {
	"27|-1", "27|-3", "16|-2",
	"16|-4", "-8|-3", "1000000|-2",
	"10|-1", "1|-5", "-32|-5",
	"3|-1", "5|-1", "1000|-3",
	"-1000|-3", "0.25|-1", "0.5|-2",
	"100000000|-4", "-243|-5", "1000000000000000|-2",
	"2|-1", "8|-2", "-1|-3",
	"2|-2", "-2|-2", "27|3",
	"16|2", "-8|3", "100|2",
	"25|-2",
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
