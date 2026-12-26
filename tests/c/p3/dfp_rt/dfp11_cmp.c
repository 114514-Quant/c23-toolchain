// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
// bid64 comparison and classification predicates.
#include <stdio.h>

typedef unsigned long long __c23_bid64_t;
__c23_bid64_t __c23_bid64_from_str(const char *s, char **endptr);
int __c23_bid64_cmp(__c23_bid64_t a, __c23_bid64_t b);
int __c23_bid64_cmp_sig(__c23_bid64_t a, __c23_bid64_t b);
int __c23_bid64_cmp_quiet(__c23_bid64_t a, __c23_bid64_t b);
int __c23_bid64_is_nan(__c23_bid64_t a);
int __c23_bid64_is_snan(__c23_bid64_t a);
int __c23_bid64_is_inf(__c23_bid64_t a);
int __c23_bid64_is_zero(__c23_bid64_t a);
int __c23_bid64_is_neg(__c23_bid64_t a);
int __c23_bid64_is_finite(__c23_bid64_t a);
int __c23_bid64_is_canonical(__c23_bid64_t a);

static const char *const sv[] = {
	"-inf", "-1.5", "-0", "0", "1.5", "inf", "nan",
};

int main(void)
{
	__c23_bid64_t v[7];
	for (unsigned i = 0; i < 7; i++)
		v[i] = __c23_bid64_from_str(sv[i], 0);
	for (unsigned i = 0; i < 7; i++) {
		printf("%s:", sv[i]);
		for (unsigned j = 0; j < 7; j++)
			printf(" %d", __c23_bid64_cmp(v[i], v[j]));
		printf("\n");
	}
	for (unsigned i = 0; i < 7; i++)
		printf("%s %d %d %d %d %d %d %d\n", sv[i], __c23_bid64_is_nan(v[i]),
		       __c23_bid64_is_snan(v[i]), __c23_bid64_is_inf(v[i]),
		       __c23_bid64_is_zero(v[i]), __c23_bid64_is_neg(v[i]),
		       __c23_bid64_is_finite(v[i]), __c23_bid64_is_canonical(v[i]));
	return 0;
}
