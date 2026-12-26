// Arithmetic rounding sweep: ties, overflow and underflow under all five
// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// decimal rounding modes (regression for mode handling in add/mul/div).
#include <stdio.h>
#include "dfp_rt_util.h"

static const char *const av[] = {
	"1", "-1", "9999999999999999", "1", "1E-300", "-1E-300",
};
static const char *const bv[] = {
	"5E-16", "5E-16", "9999999999999999", "3", "1E-120", "1E-120",
};

int main(void)
{
	for (int mode = 0; mode < 5; mode++) {
		__c23_fe_dec_setround(mode);
		printf("m%d", mode);
		for (unsigned i = 0; i < sizeof av / sizeof av[0]; i++) {
			__c23_bid64_t a = __c23_bid64_from_str(av[i], 0);
			__c23_bid64_t b = __c23_bid64_from_str(bv[i], 0);
			printf(" %016llx %016llx %016llx %016llx",
			       (unsigned long long)__c23_bid64_add(a, b),
			       (unsigned long long)__c23_bid64_sub(a, b),
			       (unsigned long long)__c23_bid64_mul(a, b),
			       (unsigned long long)__c23_bid64_div(a, b));
		}
		printf("\n");
	}
	__c23_fe_dec_setround(0);

	__c23_bid32_t x = __c23_bid32_from_str("9.999999E+96", 0);
	__c23_bid32_t y = __c23_bid32_from_str("1", 0);
	__c23_bid32_t z = __c23_bid32_from_str("3", 0);
	printf("m32 %08x %08x\n", __c23_bid32_mul(x, x),
	       __c23_bid32_div(y, z));

	__c23_bid128_t o, t, r;
	__c23_bid128_from_str(&o, "1", 0);
	__c23_bid128_from_str(&t, "3", 0);
	__c23_bid128_div(&r, &o, &t);
	printf("d128 %016llx%016llx\n",
	       (unsigned long long)r.hi, (unsigned long long)r.lo);
	return 0;
}
