/* expm1 family: large arguments overflow or saturate to +-1. */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_expm1[] = {
	"1e18", "-1e18", "-1e96",
	"887", "-887", "-14180",
	"230", "-230",
};

static const char *const a_exp2m1[] = {
	"1e18", "-1e18", "887",
	"-887", "-14180", "230",
	"-230",
};

static const char *const a_exp10m1[] = {
	"1e18", "-1e18", "887",
	"-887", "-14180", "230",
	"-230",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_expm1 / sizeof a_expm1[0]; i++) {
		CASE1_32(expm1, a_expm1[i]);
		CASE1_64(expm1, a_expm1[i]);
		CASE1_128(expm1, a_expm1[i]);
	}
	for (unsigned i = 0; i < sizeof a_exp2m1 / sizeof a_exp2m1[0]; i++) {
		CASE1_32(exp2m1, a_exp2m1[i]);
		CASE1_64(exp2m1, a_exp2m1[i]);
		CASE1_128(exp2m1, a_exp2m1[i]);
	}
	for (unsigned i = 0; i < sizeof a_exp10m1 / sizeof a_exp10m1[0]; i++) {
		CASE1_32(exp10m1, a_exp10m1[i]);
		CASE1_64(exp10m1, a_exp10m1[i]);
		CASE1_128(exp10m1, a_exp10m1[i]);
	}
	return 0;
}
