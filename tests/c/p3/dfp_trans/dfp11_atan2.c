// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// atan2d / atan2pid over the three widths.  Inputs are "y|x": C23
// atan2(y, x) takes the ordinate first, so "0|1" is atan2(0, 1) = +0.
#include <math.h>
#include "trans_util.h"

static const char *const in[] = {
	"0|0", "0|1", "0|-1", "-0|1", "-0|-1", "1|0", "-1|0", "1|1",
	"1|-1", "-1|1", "-1|-1", "2|1", "1|2", "-2|1", "0.5|0.25",
	"inf|1", "1|inf", "inf|inf", "inf|-inf", "-inf|1", "1|-inf",
	"-inf|-inf", "-inf|inf", "0|inf", "0|-inf", "-0|inf",
	"-0|-inf", "-0|0", "0|-0", "1|-0", "-1|-0",
	"3|4", "-3|4", "3|-4", "-3|-4", "0.25|0.5", "-0.25|0.5",
	"0.25|-0.5", "-0.25|-0.5", "1e-6|1e6", "-1e-6|1e6",
	"1e-6|-1e6", "-1e-6|-1e6", "1e10|1", "-1e10|1",
	"nan|1", "1|nan", "nan|nan", "1e6|1e-6", "-1e6|1e-6",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE2_32(atan2, in[i]);
		CASE2_64(atan2, in[i]);
		CASE2_128(atan2, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE2_32(atan2pi, in[i]);
		CASE2_64(atan2pi, in[i]);
		CASE2_128(atan2pi, in[i]);
	}
	return 0;
}
