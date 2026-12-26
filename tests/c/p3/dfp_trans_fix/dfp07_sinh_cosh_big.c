/* sinh / cosh: large arguments overflow to +-inf / +inf. */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_sinh[] = {
	"1e18", "-1e18", "6e17",
	"-6e17", "1e96", "-1e96",
	"230", "-230",
};

static const char *const a_cosh[] = {
	"1e18", "-1e18", "6e17",
	"-6e17", "1e96", "-1e96",
	"230", "-230",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_sinh / sizeof a_sinh[0]; i++) {
		CASE1_32(sinh, a_sinh[i]);
		CASE1_64(sinh, a_sinh[i]);
		CASE1_128(sinh, a_sinh[i]);
	}
	for (unsigned i = 0; i < sizeof a_cosh / sizeof a_cosh[0]; i++) {
		CASE1_32(cosh, a_cosh[i]);
		CASE1_64(cosh, a_cosh[i]);
		CASE1_128(cosh, a_cosh[i]);
	}
	return 0;
}
