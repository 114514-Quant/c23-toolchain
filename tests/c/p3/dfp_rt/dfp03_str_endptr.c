// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// bid64 from_str endptr behavior: consumed prefix, parse failure, specials.
#include <stdio.h>

typedef unsigned long long __c23_bid64_t;
__c23_bid64_t __c23_bid64_from_str(const char *s, char **endptr);

static const char *const sv[] = {
	"12.5xyz", " 5", "e5", "-", ".", "+.5", "1e", "1e+2x",
	"nan(2a)f", "infx", "INFINITY", "NaN", "-NAN(0)",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof sv / sizeof sv[0]; i++) {
		char *end = 0;
		__c23_bid64_t a = __c23_bid64_from_str(sv[i], &end);
		printf("%s|%ld|%016llx\n", sv[i], (long)(end - sv[i]),
		       (unsigned long long)a);
	}
	return 0;
}
