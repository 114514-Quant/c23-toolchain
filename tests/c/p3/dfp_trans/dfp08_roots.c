// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// cbrtd / rsqrtd / hypotd over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const rt[] = {
	"1", "8", "27", "-8", "-27", "0.125", "-0.125", "1e6", "1e-6",
	"0", "-0", "inf", "-inf", "nan", "1e97", "1e-101", "1000",
};

static const char *const rs[] = {
	"1", "4", "0.25", "1e6", "1e-6", "0", "-0", "inf", "-inf",
	"nan", "-1", "1e97", "1e-101", "2", "100",
};

static const char *const hy[][2] = {
	{"3", "4"}, {"1", "1"}, {"0", "0"}, {"0", "5"}, {"5", "0"},
	{"-0", "5"}, {"5", "-0"}, {"-3", "-4"}, {"inf", "3"},
	{"3", "inf"}, {"inf", "inf"}, {"inf", "-inf"}, {"-inf", "3"},
	{"nan", "3"}, {"3", "nan"}, {"1e97", "1e97"}, {"1e-101", "1e-101"},
	{"1e6", "1e6"},
};

int main(void)
{
	for (unsigned i = 0; i < sizeof rt / sizeof rt[0]; i++) {
		CASE1_32(cbrt, rt[i]);
		CASE1_64(cbrt, rt[i]);
		CASE1_128(cbrt, rt[i]);
	}
	for (unsigned i = 0; i < sizeof rs / sizeof rs[0]; i++) {
		CASE1_32(rsqrt, rs[i]);
		CASE1_64(rsqrt, rs[i]);
		CASE1_128(rsqrt, rs[i]);
	}
	for (unsigned i = 0; i < sizeof hy / sizeof hy[0]; i++) {
		char b[128];

		snprintf(b, sizeof b, "%s|%s", hy[i][0], hy[i][1]);
		CASE2_32(hypot, b);
		CASE2_64(hypot, b);
		CASE2_128(hypot, b);
	}
	return 0;
}
