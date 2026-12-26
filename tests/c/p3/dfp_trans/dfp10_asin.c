// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// asind / acosd / atand over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const as[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "0.25", "-0.25", "0.9",
	"-0.9", "2", "-2", "inf", "-inf", "nan",
	/* subnormal args: asin x ~ x stays gradual */
	"-1e-32", "-1e-99", "-1e-390", "-1e-6176",
	"1e-32", "1e-99", "1e-390", "1e-6176",
};

static const char *const ac[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "0.25", "0.9", "2", "-2",
	"inf", "-inf", "nan",
};

static const char *const at[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "2", "-2", "10", "-10",
	"inf", "-inf", "nan", "1e-6", "-1e-6",
	"-1e-95", "-1e-99", "-1e-383", "-1e-390", "-1e-6143", "-1e-6176",
	"1e-95", "1e-99", "1e-383", "1e-390", "1e-6143", "1e-6176",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof as / sizeof as[0]; i++) {
		CASE1_32(asin, as[i]);
		CASE1_64(asin, as[i]);
		CASE1_128(asin, as[i]);
	}
	for (unsigned i = 0; i < sizeof ac / sizeof ac[0]; i++) {
		CASE1_32(acos, ac[i]);
		CASE1_64(acos, ac[i]);
		CASE1_128(acos, ac[i]);
	}
	for (unsigned i = 0; i < sizeof at / sizeof at[0]; i++) {
		CASE1_32(atan, at[i]);
		CASE1_64(atan, at[i]);
		CASE1_128(atan, at[i]);
	}
	return 0;
}
