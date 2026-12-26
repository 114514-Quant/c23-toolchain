// Encode/decode round trips and non-canonical coefficient handling.
// FEATURES: lang.type.float-conv
// MODE: run
// ORACLE: none
#include <stdio.h>

typedef unsigned int u32t;
typedef unsigned long long u64t;
typedef struct { unsigned long long lo, hi; } b128t;
typedef struct {
	int sign, cls, canonical;
	char digits[36];
	int ndigits;
	long long exp;
} dtls;

void __c23_bid32_decode(dtls *info, u32t a);
void __c23_bid64_decode(dtls *info, u64t a);
u32t __c23_bid32_encode(int sign, int cls, const char *digits, long long exp);
u64t __c23_bid64_encode(int sign, int cls, const char *digits, long long exp);

static void show32(const char *tag, u32t a)
{
	dtls i;
	__c23_bid32_decode(&i, a);
	printf("%s %d %d %d %s %d %lld %08x\n", tag, i.sign, i.cls,
	       i.canonical, i.digits, i.ndigits, i.exp, a);
}

static void show64(const char *tag, u64t a)
{
	dtls i;
	__c23_bid64_decode(&i, a);
	printf("%s %d %d %d %s %d %lld %016llx\n", tag, i.sign, i.cls,
	       i.canonical, i.digits, i.ndigits, i.exp, a);
}

int main(void)
{
	show32("e1", __c23_bid32_encode(0, 1, "1234567", -3));
	show32("e2", __c23_bid32_encode(1, 1, "12345678", 0));   /* rounds */
	show32("e3", __c23_bid32_encode(0, 0, "0", 0));
	show32("e4", __c23_bid32_encode(0, 2, "", 0));           /* inf */
	show32("e5", __c23_bid32_encode(1, 3, "", 0));           /* qnan */
	show32("e6", __c23_bid32_encode(0, 4, "", 0));           /* snan */
	show64("e7", __c23_bid64_encode(0, 1, "9999999999999999", 0));
	show64("e8", __c23_bid64_encode(0, 1, "1", -398));       /* etiny */
	show64("e9", __c23_bid64_encode(0, 1, "1", 384));        /* max exp */
	show64("e10", __c23_bid64_encode(0, 1, "1", 385));       /* overflow */
	return 0;
}
