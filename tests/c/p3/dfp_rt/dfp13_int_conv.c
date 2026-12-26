// Integer conversions: from_i64/from_u64 and to_i64/to_u64 (truncation, range).
// FEATURES: lang.type.int-conv
// MODE: run
// ORACLE: none
#include <stdio.h>

typedef unsigned int __c23_bid32_t;
typedef unsigned long long __c23_bid64_t;
typedef struct {
	int sign, cls, canonical;
	char digits[36];
	int ndigits;
	long long exp;
} dtls;

void __c23_bid64_decode(dtls *info, __c23_bid64_t a);
__c23_bid64_t __c23_bid64_from_i64(long long v);
__c23_bid64_t __c23_bid64_from_u64(unsigned long long v);
long long __c23_bid64_to_i64(__c23_bid64_t a);
unsigned long long __c23_bid64_to_u64(__c23_bid64_t a);
__c23_bid64_t __c23_bid64_from_str(const char *s, char **e);

static void show(const char *tag, __c23_bid64_t a)
{
	dtls i;
	__c23_bid64_decode(&i, a);
	printf("%s %d %d %d %s %d %lld\n", tag, i.sign, i.cls, i.canonical,
	       i.digits, i.ndigits, i.exp);
}

int main(void)
{
	show("i0", __c23_bid64_from_i64(0));
	show("i12345", __c23_bid64_from_i64(12345));
	show("ineg", __c23_bid64_from_i64(-12345));
	show("imax", __c23_bid64_from_i64(0x7fffffffffffffffLL));
	show("imin", __c23_bid64_from_i64(-0x7fffffffffffffffLL - 1LL));
	show("umax", __c23_bid64_from_u64(0xffffffffffffffffULL));

	printf("%lld\n", __c23_bid64_to_i64(__c23_bid64_from_str("12345", 0)));
	printf("%lld\n", __c23_bid64_to_i64(__c23_bid64_from_str("-12345", 0)));
	printf("%lld\n", __c23_bid64_to_i64(__c23_bid64_from_str("3.9", 0)));
	printf("%lld\n", __c23_bid64_to_i64(__c23_bid64_from_str("-3.9", 0)));
	printf("%lld\n", __c23_bid64_to_i64(__c23_bid64_from_str("9223372036854775807", 0)));
	printf("%lld\n", __c23_bid64_to_i64(__c23_bid64_from_str("9223372036854775808", 0)));
	printf("%lld\n", __c23_bid64_to_i64(__c23_bid64_from_str("-9223372036854775808", 0)));
	printf("%lld\n", __c23_bid64_to_i64(__c23_bid64_from_str("1e19", 0)));
	printf("%llu\n", __c23_bid64_to_u64(__c23_bid64_from_str("18446744073709551615", 0)));
	printf("%llu\n", __c23_bid64_to_u64(__c23_bid64_from_str("-1", 0)));
	printf("%llu\n", __c23_bid64_to_u64(__c23_bid64_from_str("1e30", 0)));
	return 0;
}
