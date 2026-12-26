/* Shared helpers for the PH3-DFP-MATH tests (ELEC-691).
 *
 * The suite lint rules forbid including <math.h>/<fenv.h>, so the decimal
 * math entry points and the fenv routines used here are declared locally.
 * Operands and results travel as raw hex words so the tests never depend
 * on conversion correctness. */
#ifndef DM_MATH_UTIL_H
#define DM_MATH_UTIL_H
#include <stdio.h>
#include <string.h>
#include <stdint.h>

extern int feclearexcept(int);
extern int fetestexcept(int);
extern int fe_dec_setround(int);
extern int fe_dec_getround(void);

#define DM_FE_INVALID   0x01
#define DM_FE_DIVBYZERO 0x04
#define DM_FE_OVERFLOW  0x08
#define DM_FE_UNDERFLOW 0x10
#define DM_FE_INEXACT   0x20
#define DM_FE_ALL       0x3D

/* FE_DEC_* rounding-mode selectors (see fenv.h). */
#define DM_RND_NEAREST  0
#define DM_RND_DOWN     1
#define DM_RND_UP       2
#define DM_RND_ZERO     3

static void dm_hex32(const char *s, _Decimal32 *x)
{
	unsigned long long v = 0;
	int i;
	for (i = 0; i < 8 && s[i]; i++) {
		v <<= 4;
		v |= (unsigned long long)(s[i] <= '9' ? s[i] - '0'
		                          : s[i] - 'a' + 10);
	}
	memcpy(x, &v, 4);
}

static void dm_hex64(const char *s, _Decimal64 *x)
{
	unsigned long long v = 0;
	int i;
	for (i = 0; i < 16 && s[i]; i++) {
		v <<= 4;
		v |= (unsigned long long)(s[i] <= '9' ? s[i] - '0'
		                          : s[i] - 'a' + 10);
	}
	memcpy(x, &v, 8);
}

static void dm_hex128(const char *s, _Decimal128 *x)
{
	unsigned long long v[2] = {0, 0};
	int i, n = 0;
	while (s[n])
		n++;
	for (i = 0; i < 32; i++) {
		int pos = n - 32 + i;
		char c = pos >= 0 ? s[pos] : '0';
		v[1 - i / 16] <<= 4;
		v[1 - i / 16] |= (unsigned long long)(c <= '9' ? c - '0'
		                                  : c - 'a' + 10);
	}
	memcpy(x, v, 16);
}

static void dm_p32(_Decimal32 x)
{
	uint32_t b;
	memcpy(&b, &x, 4);
	printf("%08x", b);
}

static void dm_p64(_Decimal64 x)
{
	uint64_t b;
	memcpy(&b, &x, 8);
	printf("%016llx", (unsigned long long)b);
}

static void dm_p128(_Decimal128 x)
{
	uint64_t v[2];
	memcpy(v, &x, 16);
	printf("%016llx%016llx", (unsigned long long)v[1],
	       (unsigned long long)v[0]);
}

static void dm_flags(void)
{
	printf(" %x\n", fetestexcept(DM_FE_ALL));
	feclearexcept(DM_FE_ALL);
}
#endif
