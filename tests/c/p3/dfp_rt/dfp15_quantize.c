// Quantize: rescale to another operand's quantum exponent; invalid cases.
// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
#include <stdio.h>

typedef unsigned long long u64t;
typedef struct { unsigned long long lo, hi; } b128t;

u64t __c23_bid64_quantize(u64t a, u64t b);
void __c23_bid128_quantize(b128t *o, const b128t *a, const b128t *b);
u64t __c23_bid64_from_str(const char *s, char **e);
void __c23_bid128_from_str(b128t *o, const char *s, char **e);

int main(void)
{
	u64t a = __c23_bid64_from_str("1.23456", 0);
	u64t b = __c23_bid64_from_str("1.00", 0);
	u64t c = __c23_bid64_from_str("1", 0);
	u64t d = __c23_bid64_from_str("9.99", 0);
	u64t e = __c23_bid64_from_str("1E+2", 0);
	u64t inf = __c23_bid64_from_str("inf", 0);
	u64t nan = __c23_bid64_from_str("nan", 0);

	printf("q1 %016llx\n", __c23_bid64_quantize(a, b));   /* 1.23 */
	printf("q2 %016llx\n", __c23_bid64_quantize(a, c));   /* inexact -> NaN */
	printf("q3 %016llx\n", __c23_bid64_quantize(d, e));   /* digits > p -> NaN */
	printf("q4 %016llx\n", __c23_bid64_quantize(inf, inf));
	printf("q5 %016llx\n", __c23_bid64_quantize(a, nan));
	return 0;
}
