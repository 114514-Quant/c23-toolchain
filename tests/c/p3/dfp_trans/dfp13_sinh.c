// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// sinhd / coshd / tanhd over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const in[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "2", "-2", "10", "-10",
	"1e-6", "-1e-6", "inf", "-inf", "nan", "100", "-100",
	/* subnormal args: sinh/tanh results stay gradual (sinh x ~ x) */
	"-1e-95", "-1e-99", "-1e-383", "-1e-390", "-1e-6143", "-1e-6176",
	"1e-95", "1e-99", "1e-383", "1e-390", "1e-6143", "1e-6176",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(sinh, in[i]);
		CASE1_64(sinh, in[i]);
		CASE1_128(sinh, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(cosh, in[i]);
		CASE1_64(cosh, in[i]);
		CASE1_128(cosh, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(tanh, in[i]);
		CASE1_64(tanh, in[i]);
		CASE1_128(tanh, in[i]);
	}
	return 0;
}
