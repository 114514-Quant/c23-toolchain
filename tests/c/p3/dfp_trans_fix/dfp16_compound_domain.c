/* compoundn domain: (1+x)^n with x <= -1 (ELEC-762 bug 4 -- only
x < -1 raised a domain error; x == -1 with n < 0 is a pole and
x == -1 with n > 0 is an exact zero). */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_compoundn[] = {
	"0.5|2", "-0.1|1", "-0.1|3",
	"-0.999|2", "9|2", "-0.5|0",
	"-1|0", "-1|1", "-1|5",
	"-1|-1", "-1|-5", "-1.5|2",
	"-2|1", "-1.0000001|2", "-1e300|2",
	"-1e300|3", "1|1000000",
	/* x = -inf < -1: domain error for every n, including n = 0 */
	"-inf|-3", "-inf|-1", "-inf|0",
	"-inf|1", "-inf|2", "-inf|3",
};

/* one ulp below / above -1 at each width's precision: (1+x) < 0 is the
domain error, (1+x) > 0 is a valid base */
static const char *const a_below32[] = {
	"-1.000001|-2", "-1.000001|-1", "-1.000001|0",
	"-1.000001|1", "-1.000001|2",
};
static const char *const a_above32[] = {
	"-0.9999999|-2", "-0.9999999|-1", "-0.9999999|0",
	"-0.9999999|1", "-0.9999999|2",
};
static const char *const a_below64[] = {
	"-1.000000000000001|-2", "-1.000000000000001|-1",
	"-1.000000000000001|0", "-1.000000000000001|1",
	"-1.000000000000001|2",
};
static const char *const a_above64[] = {
	"-0.9999999999999999|-2", "-0.9999999999999999|-1",
	"-0.9999999999999999|0", "-0.9999999999999999|1",
	"-0.9999999999999999|2",
};
static const char *const a_below128[] = {
	"-1.000000000000000000000000000000001|-2",
	"-1.000000000000000000000000000000001|-1",
	"-1.000000000000000000000000000000001|0",
	"-1.000000000000000000000000000000001|1",
	"-1.000000000000000000000000000000001|2",
};
static const char *const a_above128[] = {
	"-0.9999999999999999999999999999999999|-2",
	"-0.9999999999999999999999999999999999|-1",
	"-0.9999999999999999999999999999999999|0",
	"-0.9999999999999999999999999999999999|1",
	"-0.9999999999999999999999999999999999|2",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_compoundn / sizeof a_compoundn[0]; i++) {
		CASEN_32(compoundn, a_compoundn[i]);
		CASEN_64(compoundn, a_compoundn[i]);
		CASEN_128(compoundn, a_compoundn[i]);
	}
	for (unsigned i = 0; i < sizeof a_below32 / sizeof a_below32[0]; i++) {
		CASEN_32(compoundn, a_below32[i]);
	}
	for (unsigned i = 0; i < sizeof a_above32 / sizeof a_above32[0]; i++) {
		CASEN_32(compoundn, a_above32[i]);
	}
	for (unsigned i = 0; i < sizeof a_below64 / sizeof a_below64[0]; i++) {
		CASEN_64(compoundn, a_below64[i]);
	}
	for (unsigned i = 0; i < sizeof a_above64 / sizeof a_above64[0]; i++) {
		CASEN_64(compoundn, a_above64[i]);
	}
	for (unsigned i = 0; i < sizeof a_below128 / sizeof a_below128[0]; i++) {
		CASEN_128(compoundn, a_below128[i]);
	}
	for (unsigned i = 0; i < sizeof a_above128 / sizeof a_above128[0]; i++) {
		CASEN_128(compoundn, a_above128[i]);
	}
	return 0;
}
