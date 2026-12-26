// Sign operations: neg, abs, copysign over specials in all three widths.
// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
#include <stdio.h>

typedef unsigned int u32t;
typedef unsigned long long u64t;
typedef struct { unsigned long long lo, hi; } b128t;

u32t __c23_bid32_neg(u32t a);
u32t __c23_bid32_abs(u32t a);
u32t __c23_bid32_copysign(u32t a, u32t b);
u64t __c23_bid64_neg(u64t a);
u64t __c23_bid64_abs(u64t a);
u64t __c23_bid64_copysign(u64t a, u64t b);
void __c23_bid128_neg(b128t *o, const b128t *a);
void __c23_bid128_copysign(b128t *o, const b128t *a, const b128t *b);
void __c23_bid128_abs(b128t *o, const b128t *a);
u32t __c23_bid32_from_str(const char *s, char **e);
u64t __c23_bid64_from_str(const char *s, char **e);
void __c23_bid128_from_str(b128t *o, const char *s, char **e);
int __c23_bid64_cmp(u64t a, u64t b);

static const char *const sv[] = {
	"0", "-0", "1", "-1", "2.5", "-2.5", "inf", "-inf",
	"nan", "-nan", "1e-90", "-1e-90",
};

int main(void)
{
	u32t m1 = __c23_bid32_from_str("-1", 0);
	u64t m164 = __c23_bid64_from_str("-1", 0);
	b128t m1128;
	__c23_bid128_from_str(&m1128, "-1", 0);

	for (unsigned i = 0; i < sizeof sv / sizeof sv[0]; i++) {
		u32t a = __c23_bid32_from_str(sv[i], 0);
		printf("sg32 %08x %08x %08x %08x\n", a,
		       __c23_bid32_neg(a), __c23_bid32_abs(a),
		       __c23_bid32_copysign(a, m1));
	}
	for (unsigned i = 0; i < sizeof sv / sizeof sv[0]; i++) {
		u64t a = __c23_bid64_from_str(sv[i], 0);
		printf("sg64 %016llx %016llx %016llx %016llx\n",
		       (unsigned long long)a,
		       (unsigned long long)__c23_bid64_neg(a),
		       (unsigned long long)__c23_bid64_abs(a),
		       (unsigned long long)__c23_bid64_copysign(a, m164));
	}
	for (unsigned i = 0; i < sizeof sv / sizeof sv[0]; i++) {
		b128t a, n, ab, cs;
		__c23_bid128_from_str(&a, sv[i], 0);
		__c23_bid128_neg(&n, &a);
		__c23_bid128_abs(&ab, &a);
		__c23_bid128_copysign(&cs, &a, &m1128);
		printf("sg128 %016llx%016llx %016llx%016llx"
		       " %016llx%016llx %016llx%016llx\n",
		       (unsigned long long)a.hi, (unsigned long long)a.lo,
		       (unsigned long long)n.hi, (unsigned long long)n.lo,
		       (unsigned long long)ab.hi, (unsigned long long)ab.lo,
		       (unsigned long long)cs.hi, (unsigned long long)cs.lo);
	}
	/* quiet compares across magnitudes and specials */
	static const char *const cv[] = {
		"1e-383", "-1e-383", "1e-384", "9.999999999999999e384",
		"9.999999999999999e384", "1e-383", "inf", "1e-383",
		"-inf", "1e-383", "0", "-0", "nan", "1", "1", "nan",
		"1e400", "9.999999999999999e384",
	};
	for (unsigned i = 0; i + 1 < sizeof cv / sizeof cv[0]; i += 2) {
		u64t a = __c23_bid64_from_str(cv[i], 0);
		u64t b = __c23_bid64_from_str(cv[i + 1], 0);
		printf("cp64 %d\n", __c23_bid64_cmp(a, b));
	}
	return 0;
}
