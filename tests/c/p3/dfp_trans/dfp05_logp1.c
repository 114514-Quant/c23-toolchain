// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// log1pd / logp1d / log10p1d / log2p1d over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const in[] = {
	"0", "-0", "1", "-1", "0.5", "-0.5", "1e-6", "-1e-6", "10",
	"-2", "inf", "-inf", "nan", "1e10",
	/* subnormal-range args: log1p results stay gradual */
	"-1e-95", "-1e-99", "-1e-383", "-1e-390", "-1e-6143", "-1e-6176",
	"1e-95", "1e-99", "1e-383", "1e-390", "1e-6143", "1e-6176",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(log1p, in[i]);
		CASE1_64(log1p, in[i]);
		CASE1_128(log1p, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(logp1, in[i]);
		CASE1_64(logp1, in[i]);
		CASE1_128(logp1, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(log10p1, in[i]);
		CASE1_64(log10p1, in[i]);
		CASE1_128(log10p1, in[i]);
	}
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		CASE1_32(log2p1, in[i]);
		CASE1_64(log2p1, in[i]);
		CASE1_128(log2p1, in[i]);
	}
	return 0;
}
