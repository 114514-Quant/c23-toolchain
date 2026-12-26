// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// bid128 arithmetic: exact, rounded, overflow, subnormal, division specials.
#include <stdio.h>
#include <string.h>

typedef struct { unsigned long long lo, hi; } bid128_t;
typedef struct {
	int sign, cls, canonical;
	char digits[36];
	int ndigits;
	long long exp;
} dtls;

void __c23_bid128_decode(dtls *info, const bid128_t *a);
void __c23_bid128_from_str(bid128_t *out, const char *s, char **endptr);
void __c23_bid128_add(bid128_t *out, const bid128_t *a, const bid128_t *b);
void __c23_bid128_sub(bid128_t *out, const bid128_t *a, const bid128_t *b);
void __c23_bid128_mul(bid128_t *out, const bid128_t *a, const bid128_t *b);
void __c23_bid128_div(bid128_t *out, const bid128_t *a, const bid128_t *b);

static void show(const char *tag, const bid128_t *a)
{
	dtls info;
	__c23_bid128_decode(&info, a);
	printf("%s %d %d %d %s %d %lld\n", tag, info.sign, info.cls,
	       info.canonical, info.digits, info.ndigits, info.exp);
	printf("%016llx%016llx\n", a->hi, a->lo);
}

int main(void)
{
	bid128_t one, three, zero, inf, maxf, tiny, r;
	__c23_bid128_from_str(&one, "1", 0);
	__c23_bid128_from_str(&three, "3", 0);
	__c23_bid128_from_str(&zero, "0", 0);
	__c23_bid128_from_str(&tiny, "1e-6143", 0);
	__c23_bid128_from_str(&maxf, "9.999999999999999999999999999999999e6144", 0);

	__c23_bid128_div(&r, &one, &three);
	show("d13", &r);
	__c23_bid128_mul(&r, &maxf, &maxf);
	show("ovf", &r);
	__c23_bid128_div(&r, &one, &zero);
	show("d10", &r);
	__c23_bid128_div(&r, &zero, &zero);
	show("d00", &r);
	__c23_bid128_add(&r, &tiny, &tiny);
	show("tt", &r);
	__c23_bid128_sub(&r, &tiny, &tiny);
	show("tzt", &r);
	return 0;
}
