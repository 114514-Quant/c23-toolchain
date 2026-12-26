/* exp2 / exp10 at the overflow, underflow and subnormal boundaries
of every width (exact powers of two and ten). */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_exp2[] = {
	"96", "97", "321",
	"322", "384", "385",
	"6144", "6145", "-101",
	"-102", "-383", "-384",
	"-398", "-399", "-6143",
	"-6144", "-6176", "-6177",
	"340", "-340", "1075",
	"1279", "-1075", "-1279",
	"-20410", "-20411", "-20500",
	"-20520",
};

static const char *const a_exp10[] = {
	"96", "97", "384",
	"385", "6144", "6145",
	"-101", "-102", "-383",
	"-384", "-398", "-399",
	"-6176", "-6177",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_exp2 / sizeof a_exp2[0]; i++) {
		CASE1_32(exp2, a_exp2[i]);
		CASE1_64(exp2, a_exp2[i]);
		CASE1_128(exp2, a_exp2[i]);
	}
	for (unsigned i = 0; i < sizeof a_exp10 / sizeof a_exp10[0]; i++) {
		CASE1_32(exp10, a_exp10[i]);
		CASE1_64(exp10, a_exp10[i]);
		CASE1_128(exp10, a_exp10[i]);
	}
	return 0;
}
