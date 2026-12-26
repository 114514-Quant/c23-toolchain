// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// lgammad / tgammad over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const in[] = {
	"1", "2", "3", "0.5", "-0.5", "1.5", "-1.5", "0", "-0", "-1",
	"-2", "-3", "-4", "10", "20", "70", "100", "inf", "-inf", "nan",
	"0.25", "-0.25", "5.5", "-5.5", "1e-6", "-1e-6", "0.1", "-0.1",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(lgamma, in[i]);
		CASE1_64(lgamma, in[i]);
		CASE1_128(lgamma, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(tgamma, in[i]);
		CASE1_64(tgamma, in[i]);
		CASE1_128(tgamma, in[i]);
	}
	return 0;
}
