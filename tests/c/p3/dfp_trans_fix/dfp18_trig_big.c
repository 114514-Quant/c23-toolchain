/* trig huge arguments: sind / cosd / tand at the top of every
width's exponent range (ELEC-762 bug 3 -- the D128 cases hung in
the range reduction). */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <math.h>
#include "fix_util.h"

static const char *const a_trig[] = {
	"9.99e6144", "-9.99e6144", "1e6144",
	"9.99e6143",
};

static const char *const a_trig32[] = {
	"1e96", "-1e96", "9.999999e96",
};

static const char *const a_trig64[] = {
	"1e100", "-1e100", "1e300",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a_trig32 / sizeof a_trig32[0]; i++) {
		CASE1_32(sin, a_trig32[i]);
		CASE1_32(cos, a_trig32[i]);
		CASE1_32(tan, a_trig32[i]);
	}
	for (unsigned i = 0; i < sizeof a_trig64 / sizeof a_trig64[0]; i++) {
		CASE1_64(sin, a_trig64[i]);
		CASE1_64(cos, a_trig64[i]);
		CASE1_64(tan, a_trig64[i]);
	}
	for (unsigned i = 0; i < sizeof a_trig / sizeof a_trig[0]; i++) {
		CASE1_128(sin, a_trig[i]);
		CASE1_128(cos, a_trig[i]);
		CASE1_128(tan, a_trig[i]);
	}
	return 0;
}
