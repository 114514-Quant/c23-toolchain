/* erf / erfc / tgamma / lgamma / sinh with huge arguments: erf
saturates to 1, erfc underflows to 0, the gamma functions and
sinh overflow to inf (these used to hang). */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_erf[] = {
	"1e10", "1e96", "1e6000",
};

static const char *const a_erfc[] = {
	"1e10", "1e96", "1e6000",
};

static const char *const a_lgamma[] = {
	"1e10", "1e300", "1e6000",
};

static const char *const a_tgamma[] = {
	"1e10", "9.999999e96", "1e300",
	"1e6000",
};

static const char *const a_sinh[] = {
	"1e300", "1e6000",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_erf / sizeof a_erf[0]; i++) {
		CASE1_32(erf, a_erf[i]);
		CASE1_64(erf, a_erf[i]);
		CASE1_128(erf, a_erf[i]);
	}
	for (unsigned i = 0; i < sizeof a_erfc / sizeof a_erfc[0]; i++) {
		CASE1_32(erfc, a_erfc[i]);
		CASE1_64(erfc, a_erfc[i]);
		CASE1_128(erfc, a_erfc[i]);
	}
	for (unsigned i = 0; i < sizeof a_lgamma / sizeof a_lgamma[0]; i++) {
		CASE1_32(lgamma, a_lgamma[i]);
		CASE1_64(lgamma, a_lgamma[i]);
		CASE1_128(lgamma, a_lgamma[i]);
	}
	for (unsigned i = 0; i < sizeof a_tgamma / sizeof a_tgamma[0]; i++) {
		CASE1_32(tgamma, a_tgamma[i]);
		CASE1_64(tgamma, a_tgamma[i]);
		CASE1_128(tgamma, a_tgamma[i]);
	}
	for (unsigned i = 0; i < sizeof a_sinh / sizeof a_sinh[0]; i++) {
		CASE1_32(sinh, a_sinh[i]);
		CASE1_64(sinh, a_sinh[i]);
		CASE1_128(sinh, a_sinh[i]);
	}
	return 0;
}
