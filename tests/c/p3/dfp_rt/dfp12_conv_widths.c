// WIDTH conversions: bid32<->bid64<->bid128, exact widening and rounding narrowing.
// FEATURES: lang.type.float-conv
// MODE: run
// ORACLE: none
#include <stdio.h>

typedef unsigned int __c23_bid32_t;
typedef unsigned long long __c23_bid64_t;
typedef struct { unsigned long long lo, hi; } __c23_bid128_t;
typedef struct {
	int sign, cls, canonical;
	char digits[36];
	int ndigits;
	long long exp;
} dtls;

void __c23_bid32_decode(dtls *info, __c23_bid32_t a);
void __c23_bid64_decode(dtls *info, __c23_bid64_t a);
void __c23_bid128_decode(dtls *info, const __c23_bid128_t *a);
__c23_bid32_t __c23_bid32_from_str(const char *s, char **e);
__c23_bid64_t __c23_bid64_from_str(const char *s, char **e);
void __c23_bid128_from_str(__c23_bid128_t *o, const char *s, char **e);
__c23_bid64_t __c23_bid32_to_bid64(__c23_bid32_t a);
void __c23_bid32_to_bid128(__c23_bid128_t *o, __c23_bid32_t a);
__c23_bid32_t __c23_bid64_to_bid32(__c23_bid64_t a);
void __c23_bid64_to_bid128(__c23_bid128_t *o, __c23_bid64_t a);
__c23_bid64_t __c23_bid128_to_bid64(const __c23_bid128_t *a);
__c23_bid32_t __c23_bid128_to_bid32(const __c23_bid128_t *a);

static void show32(const char *tag, __c23_bid32_t a)
{
	dtls i;
	__c23_bid32_decode(&i, a);
	printf("%s %d %d %d %s %d %lld\n", tag, i.sign, i.cls, i.canonical,
	       i.digits, i.ndigits, i.exp);
	printf("%08x\n", a);
}

static void show64(const char *tag, __c23_bid64_t a)
{
	dtls i;
	__c23_bid64_decode(&i, a);
	printf("%s %d %d %d %s %d %lld\n", tag, i.sign, i.cls, i.canonical,
	       i.digits, i.ndigits, i.exp);
	printf("%016llx\n", (unsigned long long)a);
}

static void show128(const char *tag, const __c23_bid128_t *a)
{
	dtls i;
	__c23_bid128_decode(&i, a);
	printf("%s %d %d %d %s %d %lld\n", tag, i.sign, i.cls, i.canonical,
	       i.digits, i.ndigits, i.exp);
}

int main(void)
{
	__c23_bid32_t a32 = __c23_bid32_from_str("1", 0);
	__c23_bid32_t m32 = __c23_bid32_from_str("9.999999e90", 0);
	__c23_bid32_t t32 = __c23_bid32_from_str("1e-3", 0);
	__c23_bid64_t a64 = __c23_bid64_from_str("1.2345678901234567", 0);
	__c23_bid64_t o64 = __c23_bid64_from_str("1e97", 0);
	__c23_bid64_t u64 = __c23_bid64_from_str("1e-390", 0);
	__c23_bid128_t a128, w128, r;
	__c23_bid128_from_str(&a128, "1e-6000", 0);
	__c23_bid128_from_str(&w128, "1e700", 0);

	show64("w32_64", __c23_bid32_to_bid64(a32));
	__c23_bid32_to_bid128(&r, a32);
	show128("w32_128", &r);
	show64("m32_64", __c23_bid32_to_bid64(m32));
	show64("t32_64", __c23_bid32_to_bid64(t32));
	show32("n64_32", __c23_bid64_to_bid32(a64));
	show32("o64_32", __c23_bid64_to_bid32(o64));
	show32("u64_32", __c23_bid64_to_bid32(u64));
	__c23_bid64_to_bid128(&r, a64);
	show128("w64_128", &r);
	show64("n128_64", __c23_bid128_to_bid64(&a128));
	show64("o128_64", __c23_bid128_to_bid64(&w128));
	show32("n128_32", __c23_bid128_to_bid32(&w128));
	return 0;
}
