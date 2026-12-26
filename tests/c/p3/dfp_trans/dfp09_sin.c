// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// sind / cosd / tand over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const in[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "0.25", "-0.25", "2", "-2",
	"10", "-10", "100", "1e-6", "inf", "-inf", "nan", "1e97",
	"1e-101", "0.1", "3.14159",
	/* subnormal-range args: sin/tan results stay gradual (sin x ~ x) */
	"-1e-95", "-1e-99", "-1e-383", "-1e-390", "-1e-6143", "-1e-6176",
	"1e-95", "1e-99", "1e-383", "1e-390", "1e-6143", "1e-6176",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(sin, in[i]);
		CASE1_64(sin, in[i]);
		CASE1_128(sin, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(cos, in[i]);
		CASE1_64(cos, in[i]);
		CASE1_128(cos, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(tan, in[i]);
		CASE1_64(tan, in[i]);
		CASE1_128(tan, in[i]);
	}
	return 0;
}
