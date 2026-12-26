// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// bid32 arithmetic: rounding, overflow, division specials, inf/nan rules.
#include <stdio.h>

typedef unsigned int __c23_bid32_t;
typedef struct {
	int sign, cls, canonical;
	char digits[36];
	int ndigits;
	long long exp;
} dtls;

void __c23_bid32_decode(dtls *info, __c23_bid32_t a);
__c23_bid32_t __c23_bid32_from_str(const char *s, char **endptr);
__c23_bid32_t __c23_bid32_add(__c23_bid32_t a, __c23_bid32_t b);
__c23_bid32_t __c23_bid32_sub(__c23_bid32_t a, __c23_bid32_t b);
__c23_bid32_t __c23_bid32_mul(__c23_bid32_t a, __c23_bid32_t b);
__c23_bid32_t __c23_bid32_div(__c23_bid32_t a, __c23_bid32_t b);
__c23_bid32_t __c23_bid32_neg(__c23_bid32_t a);
__c23_bid32_t __c23_bid32_abs(__c23_bid32_t a);

static void show(const char *tag, __c23_bid32_t a)
{
	dtls info;
	__c23_bid32_decode(&info, a);
	printf("%s %d %d %d %s %d %lld\n", tag, info.sign, info.cls,
	       info.canonical, info.digits, info.ndigits, info.exp);
	printf("%08x\n", a);
}

int main(void)
{
	__c23_bid32_t one = __c23_bid32_from_str("1", 0);
	__c23_bid32_t three = __c23_bid32_from_str("3", 0);
	__c23_bid32_t zero = __c23_bid32_from_str("0", 0);
	__c23_bid32_t inf = __c23_bid32_from_str("inf", 0);
	__c23_bid32_t maxf = __c23_bid32_from_str("9.999999e96", 0);
	__c23_bid32_t tiny = __c23_bid32_from_str("1e-95", 0);

	show("d13", __c23_bid32_div(one, three));
	show("ovf", __c23_bid32_mul(maxf, maxf));
	show("d10", __c23_bid32_div(one, zero));
	show("d00", __c23_bid32_div(zero, zero));
	show("i1", __c23_bid32_add(inf, one));
	show("ii", __c23_bid32_add(inf, __c23_bid32_neg(inf)));
	show("tiny", __c23_bid32_mul(tiny, tiny));
	show("tz", __c23_bid32_add(tiny, __c23_bid32_from_str("-1e-95", 0)));
	show("m33", __c23_bid32_mul(three, three));
	show("abs", __c23_bid32_abs(__c23_bid32_from_str("-2.5", 0)));
	return 0;
}
