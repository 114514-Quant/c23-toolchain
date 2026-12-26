/* dfp_cmp.c — BID comparison, classification predicates and canonicalize
 * for all three widths.  Comparisons are exact (no rounding); the total
 * order follows IEEE 754-2008: zeros compare equal regardless of sign or
 * exponent, infinities order past every finite value, NaNs are unordered.
 * cmp_sig raises FE_INVALID for any NaN operand; cmp_quiet only for a
 * signaling NaN.
 */
#include "dfp_core.h"
#include <fenv.h>

/* ---- bid32 -------------------------------------------------------------- */

static void v32(uint32_t w, int *sign, dfp_bn_t *m, long long *exp, int *cls)
{
	int can;
	dfp_decode32(&dfp_p32, w, sign, m, exp, cls, &can);
}

static int cmp32(uint32_t a, uint32_t b, int sig_any, int sig_snan)
{
	int sa, sb, ca, cb, can;
	dfp_bn_t ma, mb;
	long long ea, eb;

	v32(a, &sa, &ma, &ea, &ca);
	v32(b, &sb, &mb, &eb, &cb);
	if (ca >= 3 || cb >= 3) {
		if (sig_any || ((ca == 4 || cb == 4) && sig_snan))
			feraiseexcept(FE_INVALID);
		return 2;
	}
	/* zeros are equal; equal infinities are equal */
	if ((ca == 0 && cb == 0) || (ca == 2 && cb == 2 && sa == sb))
		return 0;
	if (ca == 0) return sb ? 1 : -1;
	if (cb == 0) return sa ? -1 : 1;
	if (ca == 2) return sa ? -1 : 1;
	if (cb == 2) return sb ? 1 : -1;
	if (sa != sb) return sa ? -1 : 1;
	{
		long long aa = ea + dfp_bn_digits(&ma) - 1;
		long long ab = eb + dfp_bn_digits(&mb) - 1;
		int s;
		if (aa != ab)
			s = aa > ab ? 1 : -1;
		else if (ea == eb)
			s = dfp_bn_cmp(&ma, &mb);
		else if (ea > eb) {
			dfp_bn_t t;
			dfp_bn_mul_pow10(&t, &ma, (int)(ea - eb));
			s = dfp_bn_cmp(&t, &mb);
		} else {
			dfp_bn_t t;
			dfp_bn_mul_pow10(&t, &mb, (int)(eb - ea));
			s = dfp_bn_cmp(&ma, &t);
		}
		if (s == 0)
			return sa == sb ? 0 : (sa ? -1 : 1);
		return sa ? -s : s;
	}
}

int __c23_bid32_cmp(uint32_t a, uint32_t b) { return cmp32(a, b, 0, 0); }
int __c23_bid32_cmp_sig(uint32_t a, uint32_t b) { return cmp32(a, b, 1, 0); }
int __c23_bid32_cmp_quiet(uint32_t a, uint32_t b) { return cmp32(a, b, 0, 1); }

int __c23_bid32_is_nan(uint32_t a) { int s, c; dfp_bn_t m; long long e; v32(a, &s, &m, &e, &c); return c >= 3; }
int __c23_bid32_is_snan(uint32_t a) { int s, c; dfp_bn_t m; long long e; v32(a, &s, &m, &e, &c); return c == 4; }
int __c23_bid32_is_inf(uint32_t a) { int s, c; dfp_bn_t m; long long e; v32(a, &s, &m, &e, &c); return c == 2; }
int __c23_bid32_is_zero(uint32_t a) { int s, c; dfp_bn_t m; long long e; v32(a, &s, &m, &e, &c); return c == 0; }
int __c23_bid32_is_neg(uint32_t a) { return (int)(a >> 31); }
int __c23_bid32_is_finite(uint32_t a) { int s, c; dfp_bn_t m; long long e; v32(a, &s, &m, &e, &c); return c <= 1; }
int __c23_bid32_is_canonical(uint32_t a) { int s, c, can; dfp_bn_t m; long long e; dfp_decode32(&dfp_p32, a, &s, &m, &e, &c, &can); return can; }

uint32_t __c23_bid32_canonicalize(uint32_t a)
{
	int s, c, can;
	dfp_bn_t m;
	long long e;
	dfp_decode32(&dfp_p32, a, &s, &m, &e, &c, &can);
	if (c == 2) return (s ? 0x80000000u : 0u) | 0x78000000u;
	if (c >= 3) return (s ? 0x80000000u : 0u) | (c == 4 ? 0x7e000000u : 0x7c000000u);
	return dfp_pack32(&dfp_p32, s, &m, e);
}

/* ---- bid64 ---- */

static void v64(uint64_t w, int *sign, dfp_bn_t *m, long long *exp, int *cls)
{
	int can;
	dfp_decode64(&dfp_p64, w, sign, m, exp, cls, &can);
}

static int cmp64(uint64_t a, uint64_t b, int sig_any, int sig_snan)
{
	int sa, sb, ca, cb, can;
	dfp_bn_t ma, mb;
	long long ea, eb;

	v64(a, &sa, &ma, &ea, &ca);
	v64(b, &sb, &mb, &eb, &cb);
	if (ca >= 3 || cb >= 3) {
		if (sig_any || ((ca == 4 || cb == 4) && sig_snan))
			feraiseexcept(FE_INVALID);
		return 2;
	}
	if ((ca == 0 && cb == 0) || (ca == 2 && cb == 2 && sa == sb))
		return 0;
	if (ca == 0) return sb ? 1 : -1;
	if (cb == 0) return sa ? -1 : 1;
	if (ca == 2) return sa ? -1 : 1;
	if (cb == 2) return sb ? 1 : -1;
	if (sa != sb) return sa ? -1 : 1;
	{
		long long aa = ea + dfp_bn_digits(&ma) - 1;
		long long ab = eb + dfp_bn_digits(&mb) - 1;
		int s;
		if (aa != ab)
			s = aa > ab ? 1 : -1;
		else if (ea == eb)
			s = dfp_bn_cmp(&ma, &mb);
		else if (ea > eb) {
			dfp_bn_t t;
			dfp_bn_mul_pow10(&t, &ma, (int)(ea - eb));
			s = dfp_bn_cmp(&t, &mb);
		} else {
			dfp_bn_t t;
			dfp_bn_mul_pow10(&t, &mb, (int)(eb - ea));
			s = dfp_bn_cmp(&ma, &t);
		}
		if (s == 0)
			return sa == sb ? 0 : (sa ? -1 : 1);
		return sa ? -s : s;
	}
}

int __c23_bid64_cmp(uint64_t a, uint64_t b) { return cmp64(a, b, 0, 0); }
int __c23_bid64_cmp_sig(uint64_t a, uint64_t b) { return cmp64(a, b, 1, 0); }
int __c23_bid64_cmp_quiet(uint64_t a, uint64_t b) { return cmp64(a, b, 0, 1); }

int __c23_bid64_is_nan(uint64_t a) { int s, c; dfp_bn_t m; long long e; v64(a, &s, &m, &e, &c); return c == 3 || c == 4; }
int __c23_bid64_is_snan(uint64_t a) { int s, c; dfp_bn_t m; long long e; v64(a, &s, &m, &e, &c); return c == 4; }
int __c23_bid64_is_inf(uint64_t a) { int s, c; dfp_bn_t m; long long e; v64(a, &s, &m, &e, &c); return c == 2; }
int __c23_bid64_is_zero(uint64_t a) { int s, c; dfp_bn_t m; long long e; v64(a, &s, &m, &e, &c); return c == 0; }
int __c23_bid64_is_neg(uint64_t a) { return (int)(a >> 63); }
int __c23_bid64_is_finite(uint64_t a) { int s, c; dfp_bn_t m; long long e; v64(a, &s, &m, &e, &c); return c <= 1; }
int __c23_bid64_is_canonical(uint64_t a) { int s, c, can; dfp_bn_t m; long long e; dfp_decode64(&dfp_p64, a, &s, &m, &e, &c, &can); return can; }

uint64_t __c23_bid64_canonicalize(uint64_t a)
{
	int s, c, can;
	dfp_bn_t m;
	long long e;
	dfp_decode64(&dfp_p64, a, &s, &m, &e, &c, &can);
	if (c == 2) return (s ? 0x8000000000000000ull : 0ull) | 0x7800000000000000ull;
	if (c >= 3) return (s ? 0x8000000000000000ull : 0ull) | (c == 4 ? 0x7e00000000000000ull : 0x7c00000000000000ull);
	return dfp_pack64(&dfp_p64, s, &m, e);
}

/* ---- bid128 ---- */

static void v128(const __c23_bid128_t *a, int *sign, dfp_bn_t *m, long long *exp, int *cls)
{
	int can;
	dfp_decode128(&dfp_p128, a->lo, a->hi, sign, m, exp, cls, &can);
}

static int cmp128(const __c23_bid128_t *a, const __c23_bid128_t *b, int sig_any, int sig_snan)
{
	int sa, sb, ca, cb, can;
	dfp_bn_t ma, mb;
	long long ea, eb;

	v128(a, &sa, &ma, &ea, &ca);
	v128(b, &sb, &mb, &eb, &cb);
	if (ca >= 3 || cb >= 3) {
		if (sig_any || ((ca == 4 || cb == 4) && sig_snan))
			feraiseexcept(FE_INVALID);
		return 2;
	}
	if (ca == 0 && cb == 0)
		return 0;
	if (ca == 2 && cb == 2)
		return sa == sb ? 0 : (sa ? -1 : 1);
	if (ca == 2) return sa ? -1 : 1;
	if (cb == 2) return sb ? 1 : -1;
	if (sa != sb) return sa ? -1 : 1;
	if (ca == 0) return sb ? 1 : -1;
	if (cb == 0) return sa ? -1 : 1;
	{
		long long aa = ea + dfp_bn_digits(&ma) - 1;
		long long ab = eb + dfp_bn_digits(&mb) - 1;
		int s;
		if (aa != ab)
			s = aa > ab ? 1 : -1;
		else if (ea == eb)
			s = dfp_bn_cmp(&ma, &mb);
		else if (ea > eb) {
			dfp_bn_t t;
			dfp_bn_mul_pow10(&t, &ma, (int)(ea - eb));
			s = dfp_bn_cmp(&t, &mb);
		} else {
			dfp_bn_t t;
			dfp_bn_mul_pow10(&t, &mb, (int)(eb - ea));
			s = dfp_bn_cmp(&ma, &t);
		}
		if (s == 0)
			return sa == sb ? 0 : (sa ? -1 : 1);
		return sa ? -s : s;
	}
}

int __c23_bid128_cmp(const __c23_bid128_t *a, const __c23_bid128_t *b) { return cmp128(a, b, 0, 0); }
int __c23_bid128_cmp_sig(const __c23_bid128_t *a, const __c23_bid128_t *b) { return cmp128(a, b, 1, 0); }
int __c23_bid128_cmp_quiet(const __c23_bid128_t *a, const __c23_bid128_t *b) { return cmp128(a, b, 0, 1); }

int __c23_bid128_is_nan(const __c23_bid128_t *a) { int s, c; dfp_bn_t m; long long e; v128(a, &s, &m, &e, &c); return c >= 3; }
int __c23_bid128_is_snan(const __c23_bid128_t *a) { int s, c; dfp_bn_t m; long long e; v128(a, &s, &m, &e, &c); return c == 4; }
int __c23_bid128_is_inf(const __c23_bid128_t *a) { int s, c; dfp_bn_t m; long long e; v128(a, &s, &m, &e, &c); return c == 2; }
int __c23_bid128_is_zero(const __c23_bid128_t *a) { int s, c; dfp_bn_t m; long long e; v128(a, &s, &m, &e, &c); return c == 0; }
int __c23_bid128_is_neg(const __c23_bid128_t *a) { return (int)(a->hi >> 63); }
int __c23_bid128_is_finite(const __c23_bid128_t *a) { int s, c; dfp_bn_t m; long long e; v128(a, &s, &m, &e, &c); return c <= 1; }
int __c23_bid128_is_canonical(const __c23_bid128_t *a) { int s, c, can; dfp_bn_t m; long long e; dfp_decode128(&dfp_p128, a->lo, a->hi, &s, &m, &e, &c, &can); return can; }

void __c23_bid128_canonicalize(__c23_bid128_t *out, const __c23_bid128_t *a)
{
	int s, c, can;
	dfp_bn_t m;
	long long e;
	dfp_decode128(&dfp_p128, a->lo, a->hi, &s, &m, &e, &c, &can);
	if (c == 2) {
		out->lo = 0;
		out->hi = (s ? 0x8000000000000000ull : 0ull) | 0x7800000000000000ull;
	} else if (c >= 3) {
		out->lo = 0;
		out->hi = (s ? 0x8000000000000000ull : 0ull) |
		          (c == 4 ? 0x7e00000000000000ull : 0x7c00000000000000ull);
	} else {
		dfp_pack128(&dfp_p128, s, &m, e, &out->lo, &out->hi);
	}
}
