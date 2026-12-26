// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// powd / powrd over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const pw[] = {
	"2|0.5", "2|2", "2|-2", "10|0.5", "10|20", "10|-20", "0.5|2",
	"0.5|-2", "1|0", "1|inf", "1|-inf", "1|nan", "0|0", "-0|0",
	"0|2", "-0|2", "0|-2", "-0|-2", "0|-3", "-0|-3", "0|0.5",
	"2|inf", "2|-inf", "0.5|inf", "0.5|-inf", "inf|0", "inf|1",
	"inf|2", "inf|-2", "-inf|2", "-inf|3", "-inf|0.5", "-inf|-2",
	"-inf|-3", "-2|2", "-2|3", "-2|0.5", "-2|inf", "-2|-inf",
	"nan|0", "nan|1", "nan|nan", "inf|inf", "inf|-inf", "3|0.25",
	"1.0000001|1000000", "9.9999999|98", "1e97|2",
};

static const char *const pr[] = {
	"2|0.5", "2|2", "2|-2", "10|0.5", "10|20", "10|-20", "0.5|2",
	"0.5|-2", "1|0", "1|inf", "1|-inf", "1|nan", "0|0", "-0|0",
	"0|2", "-0|2", "0|-2", "-0|-2", "0|-3", "-0|-3", "0|0.5",
	"2|inf", "2|-inf", "0.5|inf", "0.5|-inf", "inf|0", "inf|1",
	"inf|2", "inf|-2", "-2|2", "-2|0.5", "nan|0", "nan|nan",
	"inf|inf", "inf|-inf", "3|0.25", "1.0000001|1000000",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof pw / sizeof pw[0]; i++) {
		CASE2_32(pow, pw[i]);
		CASE2_64(pow, pw[i]);
		CASE2_128(pow, pw[i]);
	}
	for (unsigned i = 0; i < sizeof pr / sizeof pr[0]; i++) {
		CASE2_32(powr, pr[i]);
		CASE2_64(powr, pr[i]);
		CASE2_128(powr, pr[i]);
	}
	return 0;
}
