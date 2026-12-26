// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// bid128 from_str: basic values, specials, overflow, underflow, rounding.
#include <stdio.h>

typedef struct { unsigned long long lo, hi; } bid128_t;
typedef struct {
	int sign, cls, canonical;
	char digits[36];
	int ndigits;
	long long exp;
} dtls;

void __c23_bid128_decode(dtls *info, const bid128_t *a);
void __c23_bid128_from_str(bid128_t *out, const char *s, char **endptr);

static void show(const char *tag, const bid128_t *a)
{
	dtls info;
	__c23_bid128_decode(&info, a);
	printf("%s %d %d %d %s %d %lld\n", tag, info.sign, info.cls,
	       info.canonical, info.digits, info.ndigits, info.exp);
	printf("%016llx%016llx\n", a->hi, a->lo);
}

static const char *const sv[] = {
	"0", "-0", "1", "-1", "1.5", "2.5", "-2.5",
	"9999999999999999999999999999999999",
	"9.999999999999999999999999999999999e6144", "1e6145",
	"1e-6176", "1e-6177", "3.141592653589793238462643383279503",
	"12345678901234567890123456789012345", "inf", "-inf", "nan", "-nan",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof sv / sizeof sv[0]; i++) {
		bid128_t a;
		__c23_bid128_from_str(&a, sv[i], 0);
		show(sv[i], &a);
	}
	return 0;
}
