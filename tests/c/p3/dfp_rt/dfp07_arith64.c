// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// bid64 add/sub/mul/div: exact, rounded, overflow, division specials.
#include <stdio.h>
#include <string.h>

typedef unsigned long long __c23_bid64_t;
typedef struct {
	int sign, cls, canonical;
	char digits[36];
	int ndigits;
	long long exp;
} dtls;

void __c23_bid64_decode(dtls *info, __c23_bid64_t a);
__c23_bid64_t __c23_bid64_from_str(const char *s, char **endptr);
__c23_bid64_t __c23_bid64_add(__c23_bid64_t a, __c23_bid64_t b);
__c23_bid64_t __c23_bid64_sub(__c23_bid64_t a, __c23_bid64_t b);
__c23_bid64_t __c23_bid64_mul(__c23_bid64_t a, __c23_bid64_t b);
__c23_bid64_t __c23_bid64_div(__c23_bid64_t a, __c23_bid64_t b);

static void show(const char *tag, __c23_bid64_t a)
{
	dtls info;
	__c23_bid64_decode(&info, a);
	printf("%s %d %d %d %s %d %lld\n", tag, info.sign, info.cls,
	       info.canonical, info.digits, info.ndigits, info.exp);
	printf("%016llx\n", (unsigned long long)a);
}

static const char *const av[] = {
	"1.5", "1e300", "1", "5", "-0", "2.5", "1e-380", "9.99e383",
};
static const char *const bv[] = {
	"2.25", "1e300", "3", "2", "0", "0.5", "1e-10", "1e-383",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof av / sizeof av[0]; i++) {
		__c23_bid64_t a = __c23_bid64_from_str(av[i], 0);
		__c23_bid64_t b = __c23_bid64_from_str(bv[i], 0);
		char tag[8];
		strcpy(tag, "add");
		show(tag, __c23_bid64_add(a, b));
		tag[0] = 's';
		show(tag, __c23_bid64_sub(a, b));
		tag[0] = 'm';
		show(tag, __c23_bid64_mul(a, b));
		tag[0] = 'd';
		show(tag, __c23_bid64_div(a, b));
	}
	return 0;
}
