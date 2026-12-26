// Binary float <-> decimal conversions and integer conversion edge cases.
// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
#include <stdio.h>
#include <string.h>
#include "dfp_rt_util.h"

static const char *const sv[] = {
	"1", "-1", "0.1", "340.282", "9.999999e96", "1e-101",
	"inf", "-inf", "nan",
};

static const char *const iv[] = {
	"94.8", "-94.8", "0.5", "-0.5", "1e18",
	"9223372036854775807", "9223372036854775808",
	"-9223372036854775808", "1e100",
};

static const char *const uv[] = {
	"18446744073709551615", "-1", "1e30", "1e19", "0",
};

int main(void)
{
	for (unsigned i = 0; i < sizeof sv / sizeof sv[0]; i++) {
		__c23_bid64_t a = __c23_bid64_from_str(sv[i], 0);
		__c23_bid32_t b = __c23_bid32_from_str(sv[i], 0);
		float f = __c23_bid32_to_f32(b);
		double d = __c23_bid64_to_f64(a);
		unsigned int fb;
		unsigned long long db;
		memcpy(&fb, &f, sizeof fb);
		memcpy(&db, &d, sizeof db);
		printf("tf %08x %016llx\n", fb, db);
	}

	static const unsigned long long dv[] = {
		0x3ff0000000000000ULL, 0xc004000000000000ULL,
		0x3fb999999999999aULL, 0x7e37e43c8800759cULL,
		0x0000000000000001ULL, 0x0000000000000000ULL,
		0x8000000000000000ULL, 0x7ff0000000000000ULL,
		0xfff0000000000000ULL, 0x7ff8000000000000ULL,
		0x7ff0000000000001ULL,
	};
	for (unsigned i = 0; i < sizeof dv / sizeof dv[0]; i++) {
		double d;
		memcpy(&d, &dv[i], sizeof d);
		printf("ff %016llx\n", (unsigned long long)__c23_bid64_from_f64(d));
	}

	static const unsigned int fv[] = {
		0x3f800000u, 0xc0200000u, 0x3dccccccdu, 0x7f7fffffu,
		0x00000001u, 0x7f800000u, 0xff800000u, 0x7fc00000u,
		0x00000000u,
	};
	for (unsigned i = 0; i < sizeof fv / sizeof fv[0]; i++) {
		float f;
		memcpy(&f, &fv[i], sizeof f);
		printf("ff32 %08x\n", __c23_bid32_from_f32(f));
	}

	for (unsigned i = 0; i < sizeof iv / sizeof iv[0]; i++)
		printf("ti %lld\n", __c23_bid64_to_i64(__c23_bid64_from_str(iv[i], 0)));
	for (unsigned i = 0; i < sizeof uv / sizeof uv[0]; i++)
		printf("tu %llu\n", __c23_bid64_to_u64(__c23_bid64_from_str(uv[i], 0)));

	printf("fi %016llx\n", (unsigned long long)__c23_bid64_from_i64(0));
	printf("fi %016llx\n", (unsigned long long)__c23_bid64_from_i64(12345));
	printf("fi %016llx\n", (unsigned long long)__c23_bid64_from_i64(-12345));
	printf("fi %016llx\n",
	       (unsigned long long)__c23_bid64_from_i64((long long)0x7fffffffffffffffLL));
	printf("fi %016llx\n",
	       (unsigned long long)__c23_bid64_from_i64(-0x7fffffffffffffffLL - 1LL));
	printf("fu %016llx\n", (unsigned long long)__c23_bid64_from_u64(0));
	printf("fu %016llx\n", (unsigned long long)__c23_bid64_from_u64(1));
	printf("fu %016llx\n",
	       (unsigned long long)__c23_bid64_from_u64(0xffffffffffffffffULL));
	printf("fu %016llx\n",
	       (unsigned long long)__c23_bid64_from_u64(0x8000000000000000ULL));
	return 0;
}
