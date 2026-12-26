// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// bid64 fma with exactly-representable products (single rounding visible).
#include <stdio.h>

typedef unsigned long long __c23_bid64_t;
typedef struct {
	int sign, cls, canonical;
	char digits[36];
	int ndigits;
	long long exp;
} dtls;

void __c23_bid64_decode(dtls *info, __c23_bid64_t a);
__c23_bid64_t __c23_bid64_from_str(const char *s, char **endptr);
__c23_bid64_t __c23_bid64_fma(__c23_bid64_t a, __c23_bid64_t b, __c23_bid64_t c);

static void show(const char *tag, __c23_bid64_t a)
{
	dtls info;
	__c23_bid64_decode(&info, a);
	printf("%s %d %d %d %s %d %lld\n", tag, info.sign, info.cls,
	       info.canonical, info.digits, info.ndigits, info.exp);
	printf("%016llx\n", (unsigned long long)a);
}

int main(void)
{
	__c23_bid64_t two = __c23_bid64_from_str("2", 0);
	__c23_bid64_t three = __c23_bid64_from_str("3", 0);
	__c23_bid64_t half = __c23_bid64_from_str("0.5", 0);
	__c23_bid64_t m1 = __c23_bid64_from_str("-1", 0);
	__c23_bid64_t big = __c23_bid64_from_str("9999999999999999", 0);

	show("f1", __c23_bid64_fma(two, three, half));
	show("f2", __c23_bid64_fma(m1, two, half));
	show("f3", __c23_bid64_fma(big, big, m1));
	show("f4", __c23_bid64_fma(half, half, half));
	show("f5", __c23_bid64_fma(two, two, __c23_bid64_from_str("-4", 0)));
	return 0;
}
