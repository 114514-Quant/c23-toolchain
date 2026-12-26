// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// asinhd / acoshd / atanhd over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const ash[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "2", "-2", "10", "-10",
	"1e-6", "-1e-6", "inf", "-inf", "nan",
	/* subnormal args: asinh x ~ x stays gradual */
	"-1e-32", "-1e-99", "-1e-390", "-1e-6176",
	"1e-32", "1e-99", "1e-390", "1e-6176",
};

static const char *const ac[] = {
	"1", "2", "10", "1.5", "0.5", "0", "-0", "-1", "inf", "-inf",
	"nan", "1e6", "0.9",
};

static const char *const at[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "0.9", "-0.9", "2", "-2",
	"inf", "-inf", "nan", "1e-6", "-1e-6",
	"-1e-95", "-1e-99", "-1e-383", "-1e-390", "-1e-6143", "-1e-6176",
	"1e-95", "1e-99", "1e-383", "1e-390", "1e-6143", "1e-6176",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof ash / sizeof ash[0]; i++) {
		CASE1_32(asinh, ash[i]);
		CASE1_64(asinh, ash[i]);
		CASE1_128(asinh, ash[i]);
	}
	for (unsigned i = 0; i < sizeof ac / sizeof ac[0]; i++) {
		CASE1_32(acosh, ac[i]);
		CASE1_64(acosh, ac[i]);
		CASE1_128(acosh, ac[i]);
	}
	for (unsigned i = 0; i < sizeof at / sizeof at[0]; i++) {
		CASE1_32(atanh, at[i]);
		CASE1_64(atanh, at[i]);
		CASE1_128(atanh, at[i]);
	}
	return 0;
}
