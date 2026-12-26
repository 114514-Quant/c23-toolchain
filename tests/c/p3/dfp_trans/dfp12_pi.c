// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// sinpid / cospid / tanpid / asinpid / acospid / atanpid over the widths.
#include <math.h>
#include "trans_util.h"

static const char *const tr[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "0.25", "-0.25", "2", "-2",
	"0.1", "10", "inf", "-inf", "nan", "1e-6",
};

static const char *const iv[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "0.25", "-0.25", "2", "-2",
	"inf", "-inf", "nan",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof tr / sizeof tr[0]; i++) {
		CASE1_32(sinpi, tr[i]);
		CASE1_64(sinpi, tr[i]);
		CASE1_128(sinpi, tr[i]);
	}
	for (unsigned i = 0; i < sizeof tr / sizeof tr[0]; i++) {
		CASE1_32(cospi, tr[i]);
		CASE1_64(cospi, tr[i]);
		CASE1_128(cospi, tr[i]);
	}
	for (unsigned i = 0; i < sizeof tr / sizeof tr[0]; i++) {
		CASE1_32(tanpi, tr[i]);
		CASE1_64(tanpi, tr[i]);
		CASE1_128(tanpi, tr[i]);
	}
	for (unsigned i = 0; i < sizeof iv / sizeof iv[0]; i++) {
		CASE1_32(asinpi, iv[i]);
		CASE1_64(asinpi, iv[i]);
		CASE1_128(asinpi, iv[i]);
	}
	for (unsigned i = 0; i < sizeof iv / sizeof iv[0]; i++) {
		CASE1_32(acospi, iv[i]);
		CASE1_64(acospi, iv[i]);
		CASE1_128(acospi, iv[i]);
	}
	for (unsigned i = 0; i < sizeof iv / sizeof iv[0]; i++) {
		CASE1_32(atanpi, iv[i]);
		CASE1_64(atanpi, iv[i]);
		CASE1_128(atanpi, iv[i]);
	}
	return 0;
}
