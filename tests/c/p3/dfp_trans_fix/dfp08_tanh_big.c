/* tanh: large arguments saturate to +-1 (inexact cohort). */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_vals[] = {
	"1e18", "-1e18", "1e96",
	"-1e96", "230", "-230",
	"1", "-1", "0.5",
	"inf", "nan", "-inf",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_vals / sizeof a_vals[0]; i++) {
		CASE1_32(tanh, a_vals[i]);
		CASE1_64(tanh, a_vals[i]);
		CASE1_128(tanh, a_vals[i]);
	}
	return 0;
}
