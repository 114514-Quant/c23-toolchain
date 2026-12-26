// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// erfd / erfcd over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const in[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "0.25", "-0.25",
	"1e-6", "-1e-6", "2", "-2", "1.5", "-1.5", "3", "-3", "4", "-4",
	"10", "-10",
	"inf", "-inf", "nan",
	/* subnormal args: erf x ~ 2x/sqrt(pi) stays gradual */
	"-1e-95", "-1e-99", "-1e-383", "-1e-390", "-1e-6143", "-1e-6176",
	"1e-95", "1e-99", "1e-390", "1e-6143", "1e-6176",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(erf, in[i]);
		CASE1_64(erf, in[i]);
		CASE1_128(erf, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(erfc, in[i]);
		CASE1_64(erfc, in[i]);
		CASE1_128(erfc, in[i]);
	}
	return 0;
}
