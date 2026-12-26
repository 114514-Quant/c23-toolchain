// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// bid32 from_str: basic values, specials, overflow, underflow.
#include <stdio.h>
#include "dfp_rt_util.h"

static const char *const sv[] = {
	"0", "-0", "1", "-1", "1.5", "2.5", "-2.5", "100", "1e2", "1.25e-8",
	"9.999999e90", "9.999999e96", "1e97", "1e-101", "1e-102", "1234567",
	"12345678", "0.000123", "inf", "-inf", "nan", "-nan",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof sv / sizeof sv[0]; i++) {
		__c23_bid32_t a = __c23_bid32_from_str(sv[i], 0);
		pinfo32(sv[i], a);
	}
	return 0;
}
