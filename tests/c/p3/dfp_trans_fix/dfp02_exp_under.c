/* expd underflow: large negative arguments underflow to +0 with
FE_UNDERFLOW | FE_INEXACT and ERANGE (ELEC-762 bug 1). */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_d32[] = {
	"-6e17", "-6.5e17", "-7e17",
	"-1e96",
};

static const char *const a_d64[] = {
	"-6e17", "-6.5e17", "-7e17",
	"-1e300",
};

static const char *const a_d128[] = {
	"-6e17", "-6.5e17", "-6.9e17",
	"-7e17", "-1e6000",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_d32 / sizeof a_d32[0]; i++) {
		CASE1_32(exp, a_d32[i]);
		CASE1_64(exp, a_d32[i]);
		CASE1_128(exp, a_d32[i]);
	}
	for (unsigned i = 0; i < sizeof a_d64 / sizeof a_d64[0]; i++) {
		CASE1_32(exp, a_d64[i]);
		CASE1_64(exp, a_d64[i]);
		CASE1_128(exp, a_d64[i]);
	}
	for (unsigned i = 0; i < sizeof a_d128 / sizeof a_d128[0]; i++) {
		CASE1_32(exp, a_d128[i]);
		CASE1_64(exp, a_d128[i]);
		CASE1_128(exp, a_d128[i]);
	}
	return 0;
}
