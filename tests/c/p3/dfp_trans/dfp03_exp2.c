// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// exp2d / exp2m1d / expm1d over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const a[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "2", "-2", "330", "-330",
	"10000", "-10000", "inf", "-inf", "nan",
};

static const char *const b[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "1e-6", "-1e-6", "330",
	"-330", "inf", "-inf", "nan",
	/* subnormal-range args: expm1/exp2m1 results stay gradual */
	"-1e-95", "-1e-99", "-1e-383", "-1e-390", "-1e-6143", "-1e-6176",
	"1e-95", "1e-99", "1e-383", "1e-390", "1e-6143", "1e-6176",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a / sizeof a[0]; i++) {
		CASE1_32(exp2, a[i]);
		CASE1_64(exp2, a[i]);
		CASE1_128(exp2, a[i]);
	}
	for (unsigned i = 0; i < sizeof b / sizeof b[0]; i++) {
		CASE1_32(exp2m1, b[i]);
		CASE1_64(exp2m1, b[i]);
		CASE1_128(exp2m1, b[i]);
	}
	for (unsigned i = 0; i < sizeof b / sizeof b[0]; i++) {
		CASE1_32(expm1, b[i]);
		CASE1_64(expm1, b[i]);
		CASE1_128(expm1, b[i]);
	}
	return 0;
}
