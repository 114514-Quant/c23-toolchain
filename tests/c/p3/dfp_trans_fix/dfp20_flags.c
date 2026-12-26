/* flag delivery: cospid of a tiny x is inexact, hypotd of a tiny
x is inexact, powr(x, 0) is exact, lgammad(+-inf) raises no
flags (ELEC-762 bug 6). */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_cospi[] = {
	"1e-95", "1e-300", "1e-3000",
	"0.5", "1", "2",
};

static const char *const a_sinpi[] = {
	"1e-95", "1e-300", "1e-3000",
	"0.5", "1", "-1",
};

static const char *const a_hypot[] = {
	"1e-95|2", "1e-95|1", "1e-6000|2",
	"3|4", "1e300|1e300",
};

static const char *const a_lgamma[] = {
	"inf", "-inf", "1",
	"2", "0.5",
};

static const char *const a_powr[] = {
	"2|0", "0.5|0", "1e300|0",
	"2|1", "2|0.5",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_cospi / sizeof a_cospi[0]; i++) {
		CASE1_32(cospi, a_cospi[i]);
		CASE1_64(cospi, a_cospi[i]);
		CASE1_128(cospi, a_cospi[i]);
	}
	for (unsigned i = 0; i < sizeof a_sinpi / sizeof a_sinpi[0]; i++) {
		CASE1_32(sinpi, a_sinpi[i]);
		CASE1_64(sinpi, a_sinpi[i]);
		CASE1_128(sinpi, a_sinpi[i]);
	}
	for (unsigned i = 0; i < sizeof a_hypot / sizeof a_hypot[0]; i++) {
		CASE2_32(hypot, a_hypot[i]);
		CASE2_64(hypot, a_hypot[i]);
		CASE2_128(hypot, a_hypot[i]);
	}
	for (unsigned i = 0; i < sizeof a_lgamma / sizeof a_lgamma[0]; i++) {
		CASE1_32(lgamma, a_lgamma[i]);
		CASE1_64(lgamma, a_lgamma[i]);
		CASE1_128(lgamma, a_lgamma[i]);
	}
	for (unsigned i = 0; i < sizeof a_powr / sizeof a_powr[0]; i++) {
		CASE2_32(powr, a_powr[i]);
		CASE2_64(powr, a_powr[i]);
		CASE2_128(powr, a_powr[i]);
	}
	return 0;
}
