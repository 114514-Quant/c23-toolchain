// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// bid64 from_str under all five decimal rounding modes.
#include <stdio.h>

typedef unsigned long long __c23_bid64_t;
int __c23_fe_dec_setround(int round);
__c23_bid64_t __c23_bid64_from_str(const char *s, char **endptr);

static const char *const sv[] = {
	"1.225", "2.675", "-1.225", "0.5", "1.0000000000000001",
	"9.9999999999999995e2", "-9.9999999999999995e2",
	"5.0000000000000001", "-5.0000000000000001",
};

int main(void)
{
	for (int mode = 0; mode < 5; mode++) {
		__c23_fe_dec_setround(mode);
		printf("m%d", mode);
		for (unsigned i = 0; i < sizeof sv / sizeof sv[0]; i++) {
			__c23_bid64_t v = __c23_bid64_from_str(sv[i], 0);
			printf(" %016llx", (unsigned long long)v);
		}
		printf("\n");
	}
	__c23_fe_dec_setround(0);
	return 0;
}
