// MODE: run
// ORACLE: none
// FIX-P2-MAN103: the runtime string parser __c23_bid128_from_str sets *endptr on success, like
// __c23_bid32_from_str/__c23_bid64_from_str (it left it untouched). Expected output: the end offset
// of the parsed subject sequence (C23 7.24.1.6), the same for the three widths; "junk" has no
// subject sequence (offset 0). These internal parsers do not skip leading white space (strtodN does).
// FEATURES: lang.c23.decimal-float lib.dfp.runtime
#include <stdint.h>
#include <stdio.h>

typedef struct { uint64_t lo, hi; } bid128_t;
uint32_t __c23_bid32_from_str(const char *s, char **endptr);
uint64_t __c23_bid64_from_str(const char *s, char **endptr);
void __c23_bid128_from_str(bid128_t *out, const char *s, char **endptr);

int main(void)
{
	static const char *const in[] = { "1.25E3xyz", "-0.5)", "inf!", "-Infinity+", "nan;", "7", "junk", "0x1p3" };
	for (unsigned i = 0; i < sizeof in / sizeof in[0]; i++) {
		const char *s = in[i];
		char *e32 = (char *)1, *e64 = (char *)1, *e128 = (char *)1;
		bid128_t r;
		(void)__c23_bid32_from_str(s, &e32);
		(void)__c23_bid64_from_str(s, &e64);
		__c23_bid128_from_str(&r, s, &e128);
		printf("\"%s\": %d %d %d\n", s, (int)(e32 - s), (int)(e64 - s), (int)(e128 - s));
	}
	return 0;
}
