/* Shared helpers for the PH3-DFP-BID-RT tests (ELEC-669). */
#ifndef DFP_RT_UTIL_H
#define DFP_RT_UTIL_H
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "dfp_bid.h"

static void pinfo(const char *tag, const __c23_dfp_info_t *i)
{
	printf("%s %d %d %d %s %d %lld\n", tag, i->sign, i->cls, i->canonical,
	       i->digits, i->ndigits, i->exp);
}

static void pinfo32(const char *tag, __c23_bid32_t a)
{
	__c23_dfp_info_t info;
	__c23_bid32_decode(&info, a);
	pinfo(tag, &info);
	printf("%08x\n", a);
}

static void pinfo64(const char *tag, __c23_bid64_t a)
{
	__c23_dfp_info_t info;
	__c23_bid64_decode(&info, a);
	pinfo(tag, &info);
	printf("%016llx\n", (unsigned long long)a);
}

static void pinfo128(const char *tag, const __c23_bid128_t *a)
{
	__c23_dfp_info_t info;
	__c23_bid128_decode(&info, a);
	pinfo(tag, &info);
	printf("%016llx%016llx\n", (unsigned long long)a->hi, (unsigned long long)a->lo);
}
#endif
