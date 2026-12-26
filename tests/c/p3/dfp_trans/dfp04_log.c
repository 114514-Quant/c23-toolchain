// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// logd / log10d / log2d over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const in[] = {
	"1", "2", "10", "0.5", "1e-6", "1e6", "0", "-0", "-1", "-2",
	"inf", "-inf", "nan", "1e97", "1e-101",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(log, in[i]);
		CASE1_64(log, in[i]);
		CASE1_128(log, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(log10, in[i]);
		CASE1_64(log10, in[i]);
		CASE1_128(log10, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(log2, in[i]);
		CASE1_64(log2, in[i]);
		CASE1_128(log2, in[i]);
	}
	return 0;
}
