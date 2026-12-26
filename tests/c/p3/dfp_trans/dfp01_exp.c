// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// expd: decimal exp over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const in[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "2", "-2", "10", "-10",
	"0.001", "-0.001", "88", "-88", "230", "-230", "4000", "-4000",
	/* regression: inexact results must keep the full p-digit cohort
	 * (minimum-exponent member), not the preferred-exponent form */
	"20.03243", "3.87733998525", "-21.9181558523",
	/* large negative args: results land in each width's subnormal
	 * range (gradual underflow) or underflow to zero */
	"-90.5", "-225", "-230", "-236", "-240", "-890", "-895",
	"-14150", "-14160", "-14180",
	"inf", "-inf", "nan",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(exp, in[i]);
		CASE1_64(exp, in[i]);
		CASE1_128(exp, in[i]);
	}
	return 0;
}
