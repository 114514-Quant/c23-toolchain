// Width conversions: exact widening sweeps and mode-dependent narrowing.
// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
#include <stdio.h>
#include "dfp_rt_util.h"

static const char *const wv[] = {
	"1", "-0", "9.999999e90", "1.234567", "1e-90", "inf", "-inf",
};
static const char *const w6[] = {
	"1.2345678901234567", "-1e-383", "9.999999999999999e384", "0",
};
static const char *const n64[] = {
	"1.234567890123456", "9.999999e96", "1e-390", "1E+97",
};
static const char *const n128[] = {
	"1.2345678901234567890123456789012345",
	"1.23456789012345678901234567890123",
	"1E+6144",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof wv / sizeof wv[0]; i++) {
		__c23_bid32_t a = __c23_bid32_from_str(wv[i], 0);
		__c23_bid64_t b = __c23_bid32_to_bid64(a);
		__c23_bid128_t c;
		__c23_bid32_to_bid128(&c, a);
		printf("w32 %08x %016llx %016llx%016llx\n", a,
		       (unsigned long long)b,
		       (unsigned long long)c.hi, (unsigned long long)c.lo);
	}
	for (unsigned i = 0; i < sizeof w6 / sizeof w6[0]; i++) {
		__c23_bid64_t a = __c23_bid64_from_str(w6[i], 0);
		__c23_bid128_t c;
		__c23_bid64_to_bid128(&c, a);
		printf("w64 %016llx %016llx%016llx\n",
		       (unsigned long long)a,
		       (unsigned long long)c.hi, (unsigned long long)c.lo);
	}
	for (int mode = 0; mode < 5; mode++) {
		__c23_fe_dec_setround(mode);
		printf("n%d", mode);
		for (unsigned i = 0; i < sizeof n64 / sizeof n64[0]; i++) {
			__c23_bid64_t v = __c23_bid64_from_str(n64[i], 0);
			printf(" %08x", __c23_bid64_to_bid32(v));
		}
		for (unsigned i = 0; i < sizeof n128 / sizeof n128[0]; i++) {
			__c23_bid128_t v;
			__c23_bid128_from_str(&v, n128[i], 0);
			printf(" %016llx",
			       (unsigned long long)__c23_bid128_to_bid64(&v));
		}
		printf("\n");
	}
	__c23_fe_dec_setround(0);
	return 0;
}
