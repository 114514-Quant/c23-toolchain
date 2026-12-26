/* special values (zeros, infinities, NaN) of the exp family. */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_vals[] = {
	"0", "-0", "inf",
	"-inf", "nan",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_vals / sizeof a_vals[0]; i++) {
		CASE1_32(exp, a_vals[i]);
		CASE1_64(exp, a_vals[i]);
		CASE1_128(exp, a_vals[i]);
	}
	for (unsigned i = 0; i < sizeof a_vals / sizeof a_vals[0]; i++) {
		CASE1_32(expm1, a_vals[i]);
		CASE1_64(expm1, a_vals[i]);
		CASE1_128(expm1, a_vals[i]);
	}
	for (unsigned i = 0; i < sizeof a_vals / sizeof a_vals[0]; i++) {
		CASE1_32(exp2, a_vals[i]);
		CASE1_64(exp2, a_vals[i]);
		CASE1_128(exp2, a_vals[i]);
	}
	for (unsigned i = 0; i < sizeof a_vals / sizeof a_vals[0]; i++) {
		CASE1_32(exp10, a_vals[i]);
		CASE1_64(exp10, a_vals[i]);
		CASE1_128(exp10, a_vals[i]);
	}
	for (unsigned i = 0; i < sizeof a_vals / sizeof a_vals[0]; i++) {
		CASE1_32(exp2m1, a_vals[i]);
		CASE1_64(exp2m1, a_vals[i]);
		CASE1_128(exp2m1, a_vals[i]);
	}
	for (unsigned i = 0; i < sizeof a_vals / sizeof a_vals[0]; i++) {
		CASE1_32(exp10m1, a_vals[i]);
		CASE1_64(exp10m1, a_vals[i]);
		CASE1_128(exp10m1, a_vals[i]);
	}
	for (unsigned i = 0; i < sizeof a_vals / sizeof a_vals[0]; i++) {
		CASE1_32(sinh, a_vals[i]);
		CASE1_64(sinh, a_vals[i]);
		CASE1_128(sinh, a_vals[i]);
	}
	for (unsigned i = 0; i < sizeof a_vals / sizeof a_vals[0]; i++) {
		CASE1_32(cosh, a_vals[i]);
		CASE1_64(cosh, a_vals[i]);
		CASE1_128(cosh, a_vals[i]);
	}
	for (unsigned i = 0; i < sizeof a_vals / sizeof a_vals[0]; i++) {
		CASE1_32(tanh, a_vals[i]);
		CASE1_64(tanh, a_vals[i]);
		CASE1_128(tanh, a_vals[i]);
	}
	return 0;
}
