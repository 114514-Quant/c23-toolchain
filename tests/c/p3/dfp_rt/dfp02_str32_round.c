// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// bid32 from_str under all five decimal rounding modes.
#include <stdio.h>
#include "dfp_rt_util.h"

static const char *const sv[] = {
	"1.225", "2.675", "-1.225", "0.5", "-0.5", "7.5", "8.5",
	"9.9999955e2", "-9.9999955e2", "1.0000001",
};

int main(void)
{
	for (int mode = 0; mode < 5; mode++) {
		__c23_fe_dec_setround(mode);
		printf("m%d", mode);
		for (unsigned i = 0; i < sizeof sv / sizeof sv[0]; i++) {
			__c23_bid32_t a = __c23_bid32_from_str(sv[i], 0);
			printf(" %08x", a);
		}
		printf("\n");
	}
	__c23_fe_dec_setround(0);
	return 0;
}
