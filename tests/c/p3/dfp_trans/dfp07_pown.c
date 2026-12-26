// FEATURES: libc.math.dfp-trans
// MODE: run
// ORACLE: oracle.py
// pownd / rootnd / compoundnd over the three widths.
#include <math.h>
#include "trans_util.h"

static const char *const pn[] = {
	"2|0", "2|1", "2|2", "2|10", "2|-2", "2|-10", "0.5|2", "0.5|-2",
	"0|0", "-0|0", "0|3", "-0|3", "0|-3", "-0|-3", "-2|2", "-2|3",
	"-2|0", "1|0", "1|1000", "inf|2", "inf|-2", "-inf|3", "-inf|2",
	"-inf|-3", "nan|0", "2|1000", "2|-1000", "10|22", "10|-22",
};

static const char *const rt[] = {
	"8|3", "27|3", "-8|3", "-27|3", "16|4", "2|2", "2|0", "0|2",
	"-0|3", "0|3", "0|0", "-0|0", "inf|2", "inf|3", "-inf|3",
	"-inf|2", "nan|2", "1|5", "0.25|2", "100|2", "-4|2",
};

static const char *const cp[] = {
	"0.1|12", "0.1|-12", "0.5|4", "0.5|-4", "0|5", "0|-5",
	"-1|2", "-1|3", "-1|-2", "inf|2", "inf|-2", "-inf|3",
	"nan|2", "0.5|0", "0.25|8", "0.1|3", "-0.5|4", "-0.5|-4",
	"2|3", "-2|3",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof pn / sizeof pn[0]; i++) {
		CASEN_32(pown, pn[i]);
		CASEN_64(pown, pn[i]);
		CASEN_128(pown, pn[i]);
	}
	for (unsigned i = 0; i < sizeof rt / sizeof rt[0]; i++) {
		CASEN_32(rootn, rt[i]);
		CASEN_64(rootn, rt[i]);
		CASEN_128(rootn, rt[i]);
	}
	for (unsigned i = 0; i < sizeof cp / sizeof cp[0]; i++) {
		CASEN_32(compoundn, cp[i]);
		CASEN_64(compoundn, cp[i]);
		CASEN_128(compoundn, cp[i]);
	}
	return 0;
}
