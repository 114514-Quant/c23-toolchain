// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// Decimal rounding-mode control: expd / logd / powd under each mode.
#include <fenv.h>
#include <math.h>
#include "trans_util.h"

static const struct {
	const char *fn;
	const char *in;
} cases[] = {
	{"exp", "1"},	{"exp", "-1"},	{"exp", "0.5"},
	{"log", "2"},	{"log", "0.5"},	{"log10", "2"},
	{"pow", "2|0.5"}, {"pow", "10|-3"}, {"exp10", "0.5"},
	{"exp2", "0.5"}, {"sin", "1"},	{"log1p", "0.5"},
	{"expm1", "0.5"},
};

static void run1(int w, const char *fn, const char *in)
{
	if (w == 32) {
		if (!strcmp(fn, "exp"))
			CASE1_32(exp, in);
		else if (!strcmp(fn, "log"))
			CASE1_32(log, in);
		else if (!strcmp(fn, "log10"))
			CASE1_32(log10, in);
		else if (!strcmp(fn, "pow"))
			CASE2_32(pow, in);
		else if (!strcmp(fn, "exp10"))
			CASE1_32(exp10, in);
		else if (!strcmp(fn, "exp2"))
			CASE1_32(exp2, in);
		else if (!strcmp(fn, "sin"))
			CASE1_32(sin, in);
		else if (!strcmp(fn, "log1p"))
			CASE1_32(log1p, in);
		else
			CASE1_32(expm1, in);
	} else if (w == 64) {
		if (!strcmp(fn, "exp"))
			CASE1_64(exp, in);
		else if (!strcmp(fn, "log"))
			CASE1_64(log, in);
		else if (!strcmp(fn, "log10"))
			CASE1_64(log10, in);
		else if (!strcmp(fn, "pow"))
			CASE2_64(pow, in);
		else if (!strcmp(fn, "exp10"))
			CASE1_64(exp10, in);
		else if (!strcmp(fn, "exp2"))
			CASE1_64(exp2, in);
		else if (!strcmp(fn, "sin"))
			CASE1_64(sin, in);
		else if (!strcmp(fn, "log1p"))
			CASE1_64(log1p, in);
		else
			CASE1_64(expm1, in);
	} else {
		if (!strcmp(fn, "exp"))
			CASE1_128(exp, in);
		else if (!strcmp(fn, "log"))
			CASE1_128(log, in);
		else if (!strcmp(fn, "log10"))
			CASE1_128(log10, in);
		else if (!strcmp(fn, "pow"))
			CASE2_128(pow, in);
		else if (!strcmp(fn, "exp10"))
			CASE1_128(exp10, in);
		else if (!strcmp(fn, "exp2"))
			CASE1_128(exp2, in);
		else if (!strcmp(fn, "sin"))
			CASE1_128(sin, in);
		else if (!strcmp(fn, "log1p"))
			CASE1_128(log1p, in);
		else
			CASE1_128(expm1, in);
	}
}

int main(void)
{
	static const int modes[] = {
		FE_DEC_TONEAREST, FE_DEC_DOWNWARD, FE_DEC_UPWARD,
		FE_DEC_TOWARDZERO, FE_DEC_TONEARESTFROMZERO,
	};

	for (unsigned m = 0; m < sizeof modes / sizeof modes[0]; m++) {
		printf("mode %d %d\n", m, __c23_fe_dec_setround(modes[m]));
		for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
			run1(32, cases[i].fn, cases[i].in);
			run1(64, cases[i].fn, cases[i].in);
			run1(128, cases[i].fn, cases[i].in);
		}
	}
	return 0;
}
