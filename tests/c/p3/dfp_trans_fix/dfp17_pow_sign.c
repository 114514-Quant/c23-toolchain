/* pow with a negative base and a huge integral exponent: the sign
must follow the parity of the exponent (ELEC-762 bug 5 --
powd64(-1, 1e6) used to come out as -1). */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_pow[] = {
	"-1|1e6", "-1|1000001", "-1|-1e6",
	"-1|0", "-10|-1e6", "-2|1e6",
	"-2|1000001", "-10|1e6", "-1.5|4",
	"-1.5|1e6", "-1.5|1000001", "-0.5|1e6",
	"-0.5|1000001", "-8|3", "-1e300|2",
	"-1e300|3", "-1e300|-2",
};

static const char *const a_pown[] = {
	"-1|1000000", "-1|1000001", "-1|-1000000",
	"-10|-1000000", "-2|1000000", "-2|1000001",
	"-0.5|1000000", "-0.5|1000001", "-1.5|1000000",
	"-1.5|1000001",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_pown / sizeof a_pown[0]; i++) {
		CASEN_32(pown, a_pown[i]);
		CASEN_64(pown, a_pown[i]);
		CASEN_128(pown, a_pown[i]);
	}
	for (unsigned i = 0; i < sizeof a_pow / sizeof a_pow[0]; i++) {
		CASE2_32(pow, a_pow[i]);
		CASE2_64(pow, a_pow[i]);
		CASE2_128(pow, a_pow[i]);
	}
	return 0;
}
