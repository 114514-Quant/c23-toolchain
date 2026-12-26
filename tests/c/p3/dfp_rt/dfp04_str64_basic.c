// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// bid64 from_str: basic values, specials, overflow, underflow, subnormals.
#include <stdio.h>

typedef unsigned int __c23_bid32_t;
typedef unsigned long long __c23_bid64_t;
typedef struct { unsigned long long lo, hi; } __c23_bid128_t;
typedef struct {
	int sign, cls, canonical;
	char digits[36];
	int ndigits;
	long long exp;
} __c23_dfp_info_t;

void __c23_bid64_decode(__c23_dfp_info_t *info, __c23_bid64_t a);
__c23_bid64_t __c23_bid64_from_str(const char *s, char **endptr);

static void pinfo64(const char *tag, __c23_bid64_t a)
{
	__c23_dfp_info_t info;
	__c23_bid64_decode(&info, a);
	printf("%s %d %d %d %s %d %lld\n", tag, info.sign, info.cls,
	       info.canonical, info.digits, info.ndigits, info.exp);
	printf("%016llx\n", (unsigned long long)a);
}

static const char *const sv[] = {
	"0", "-0", "1", "-1", "1.5", "9999999999999999",
	"9.999999999999999e383", "1e384", "1e-398", "1e-399",
	"1.234567890123456e-380", "12345678901234567", "0.000123",
	"inf", "-inf", "nan", "-nan",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof sv / sizeof sv[0]; i++) {
		__c23_bid64_t a = __c23_bid64_from_str(sv[i], 0);
		pinfo64(sv[i], a);
	}
	return 0;
}
