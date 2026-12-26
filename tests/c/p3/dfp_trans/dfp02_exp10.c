// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// exp10d / exp10m1d over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const a[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "2", "-2", "96", "-96",
	"97", "-97", "1000", "-1000", "inf", "-inf", "nan",
};

static const char *const b[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "2", "-2", "1e-6", "-1e-6",
	"96", "-96", "97", "inf", "-inf", "nan",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof a / sizeof a[0]; i++) {
		CASE1_32(exp10, a[i]);
		CASE1_64(exp10, a[i]);
		CASE1_128(exp10, a[i]);
	}
	for (unsigned i = 0; i < sizeof b / sizeof b[0]; i++) {
		CASE1_32(exp10m1, b[i]);
		CASE1_64(exp10m1, b[i]);
		CASE1_128(exp10m1, b[i]);
	}
	return 0;
}
