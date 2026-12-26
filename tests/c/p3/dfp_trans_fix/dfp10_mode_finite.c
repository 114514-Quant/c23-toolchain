/* directed rounding: finite and subnormal results of the exp
family under all five decimal rounding modes. */

// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
#include <fenv.h>
#include <math.h>
#include <string.h>
#include "fix_util.h"

static const struct {
	const char *fn;
	const char *in;
} cases[] = {
	{"exp", "887"},
	{"exp", "-887"},
	{"exp", "-14180"},
	{"expm1", "-14180"},
	{"exp2", "400"},
	{"exp10", "300"},
	{"sinh", "230"},
	{"tanh", "230"},
};

static void run1(int w, const char *fn, const char *in)
{
	if (w == 32) {
		if (!strcmp(fn, "exp"))
			CASE1_32(exp, in);
		else if (!strcmp(fn, "expm1"))
			CASE1_32(expm1, in);
		else if (!strcmp(fn, "exp2"))
			CASE1_32(exp2, in);
		else if (!strcmp(fn, "exp10"))
			CASE1_32(exp10, in);
		else if (!strcmp(fn, "sinh"))
			CASE1_32(sinh, in);
		else if (!strcmp(fn, "tanh"))
			CASE1_32(tanh, in);
		else
			CASE1_32(tanh, in);
	} else if (w == 64) {
		if (!strcmp(fn, "exp"))
			CASE1_64(exp, in);
		else if (!strcmp(fn, "expm1"))
			CASE1_64(expm1, in);
		else if (!strcmp(fn, "exp2"))
			CASE1_64(exp2, in);
		else if (!strcmp(fn, "exp10"))
			CASE1_64(exp10, in);
		else if (!strcmp(fn, "sinh"))
			CASE1_64(sinh, in);
		else if (!strcmp(fn, "tanh"))
			CASE1_64(tanh, in);
		else
			CASE1_64(tanh, in);
	} else {
		if (!strcmp(fn, "exp"))
			CASE1_128(exp, in);
		else if (!strcmp(fn, "expm1"))
			CASE1_128(expm1, in);
		else if (!strcmp(fn, "exp2"))
			CASE1_128(exp2, in);
		else if (!strcmp(fn, "exp10"))
			CASE1_128(exp10, in);
		else if (!strcmp(fn, "sinh"))
			CASE1_128(sinh, in);
		else if (!strcmp(fn, "tanh"))
			CASE1_128(tanh, in);
		else
			CASE1_128(tanh, in);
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
