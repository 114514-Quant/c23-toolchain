/* dfp_string.c — string <-> decimal conversions, decode/encode info and
 * the quantum (exponent) operations.
 *
 * from_str accepts [+-]? ( digits [. digits?] | . digits ) ([eE][+-]?digits)?
 * and the case-insensitive specials inf / infinity / nan[(hexdigits)].
 * Leading zeros are stripped; at most DFP_STR_MAX significant digits are
 * kept exactly, any further digits become an exact fractional tail
 * (num/den) handed to dfp_round, so ties and directed modes stay correct.
 * ERANGE is set on overflow / underflow like strtod.
 */
#include <errno.h>
#include <fenv.h>

#include "dfp_core.h"

#define DFP_STR_MAX 1100

/* ---- tiny local string helpers ------------------------------------------ */

static int s_len(const char *s)
{
	int n = 0;

	while (s[n])
		n++;
	return n;
}

static int s_lcase(char c)
{
	return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

static int s_prefix_ci(const char *s, const char *lit)
{
	int i;

	for (i = 0; lit[i]; i++) {
		if (s_lcase(s[i]) != s_lcase(lit[i]))
			return 0;
	}
	return 1;
}

static int s_isdig(char c)
{
	return c >= '0' && c <= '9';
}

static int s_ishex(char c)
{
	return s_isdig(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static unsigned int inf32(int sign)
{
	return (unsigned int)sign << 31 | 0x78000000u;
}

static unsigned long long inf64(int sign)
{
	return (unsigned long long)sign << 63 | 0x7800000000000000ull;
}

/* ---- number parser ------------------------------------------------------- */

struct parsed_num {
	int ok;
	int sign;              /* 0 = +, 1 = - */
	int cls;               /* 0 zero, 1 finite, 2 inf, 3 qnan */
	char dig[DFP_STR_MAX]; /* significant digits, no leading zeros */
	int nd;                /* digits kept exactly */
	int dropped;           /* significant digits dropped beyond DFP_STR_MAX */
	char tail[DFP_STR_MAX];/* the dropped digits (up to DFP_STR_MAX) */
	int ntail;
	long long exp;         /* value = sign * D * 10^exp, D = digits */
};

static long long parse_exp(const char *p, const char **end)
{
	long long v = 0;
	int neg = 0, any = 0;

	if (*p == '+' || *p == '-') {
		neg = (*p == '-');
		p++;
	}
	while (s_isdig(*p)) {
		if (v < 1000000)
			v = v * 10 + (*p - '0');
		any = 1;
		p++;
	}
	*end = any ? p : 0;
	if (!any)
		return 0;
	if (v > 1000000)
		v = 1000000;
	return neg ? -v : v;
}

static void parse_num(const char *s, const char **end, struct parsed_num *r)
{
	const char *p = s, *q;
	int intdig = 0, fracdig = 0, seen_dot = 0;
	long long ev = 0;

	r->ok = 0;
	r->sign = 0;
	r->cls = 1;
	r->nd = 0;
	r->dropped = 0;
	r->ntail = 0;
	r->exp = 0;

	if (*p == '+' || *p == '-') {
		r->sign = (*p == '-');
		p++;
	}

	/* specials */
	if (s_prefix_ci(p, "infinity")) {
		r->cls = 2;
		r->ok = 1;
		*end = p + 8;
		return;
	}
	if (s_prefix_ci(p, "inf")) {
		r->cls = 2;
		r->ok = 1;
		*end = p + 3;
		return;
	}
	if (s_prefix_ci(p, "nan")) {
		r->cls = 3;
		r->ok = 1;
		p += 3;
		if (*p == '(') {
			const char *h = p + 1;
			while (s_ishex(*h))
				h++;
			if (h > p + 1 && *h == ')')
				*end = h + 1;
			else
				*end = p;      /* malformed payload: stop after "nan" */
			return;
		}
		*end = p;
		return;
	}

	/* digits [. digits] [eE exp] */
	q = p;
	while (s_isdig(*q)) {
		intdig++;
		q++;
	}
	if (*q == '.') {
		seen_dot = 1;
		q++;
		while (s_isdig(*q)) {
			fracdig++;
			q++;
		}
	}
	if (intdig == 0 && fracdig == 0) {
		if (seen_dot)
			*end = p;          /* consumed sign only */
		else
			*end = s;
		return;
	}
	r->ok = 1;

	/* exponent */
	if (*q == 'e' || *q == 'E') {
		const char *e2;
		long long v = parse_exp(q + 1, &e2);
		if (e2) {
			ev = v;
			q = e2;
		}
		/* "1e" with no exponent digits: the 'e' is not consumed */
	}
	*end = q;

	/* collect digits (integer part then fraction), strip leading zeros */
	{
		const char *d = p;
		int total = intdig + fracdig;
		int i, lead = 1;

		for (i = 0; i < total; i++) {
			char c = *d;
			if (c == '.') {
				d++;
				i--;        /* '.' does not count as a digit */
				continue;
			}
			if (c != '0')
				lead = 0;
			if (lead) {
				d++;
				continue;   /* skip leading zero */
			}
			if (r->nd < DFP_STR_MAX) {
				r->dig[r->nd++] = c;
			} else if (r->ntail < DFP_STR_MAX) {
				r->tail[r->ntail++] = c;
			} else {
				r->dropped++;   /* beyond any representable tail */
			}
			d++;
		}
	}
	if (r->nd == 0) {
		r->cls = 0;             /* all zeros: keep the quantum exponent */
		r->exp = ev - fracdig;
		return;
	}
	r->exp = ev - fracdig;
}

/* ---- public: from_str ---------------------------------------------------- */

static void str_result(const struct parsed_num *r, const dfp_params_t *pm,
                       int *cls, dfp_bn_t *m, long long *exp, int *flags)
{
	dfp_bn_t C, tn, td;

	if (r->cls >= 2) {
		*cls = r->cls;
		return;
	}
	if (r->cls == 0) {
		*cls = 0;
		dfp_bn_zero(m);
		*exp = r->exp;          /* zero keeps its quantum exponent */
		return;
	}
	dfp_bn_from_dec(&C, r->dig, r->nd);
	if (r->ntail > 0) {
		dfp_bn_from_dec(&tn, r->tail, r->ntail);
		dfp_bn_pow10(&td, r->ntail);
	} else if (r->dropped > 0) {
		dfp_bn_set_u32(&tn, 1);
		dfp_bn_set_u32(&td, 0);       /* sticky-only tail, positive */
	}
	*exp = r->exp;
	{
		int have_tail = (r->ntail > 0) || (r->dropped > 0);
		dfp_round(pm, r->sign, &C, r->exp,
		          have_tail ? &tn : 0, r->ntail > 0 ? &td : 0, 1,
		          cls, m, exp, flags);
	}
}

static void str_errno(int flags)
{
	if (flags & (FE_OVERFLOW | FE_UNDERFLOW))
		errno = ERANGE;
}

/* ---- public: decode / encode -------------------------------------------- */

static void fill_info(__c23_dfp_info_t *info, int sign, int cls, int can,
                      const dfp_bn_t *m, long long exp)
{
	info->sign = sign;
	info->cls = cls;
	info->canonical = cls >= 2 ? 1 : can;
	if (cls >= 2) {
		info->digits[0] = '0';
		info->digits[1] = '\0';
		info->ndigits = 1;
		info->exp = 0;
		return;
	}
	info->ndigits = dfp_bn_to_dec(info->digits, m);
	info->exp = exp;
}

void __c23_bid32_decode(__c23_dfp_info_t *info, __c23_bid32_t a)
{
	int sign, cls, can;
	dfp_bn_t m;
	long long exp;

	dfp_decode32(&dfp_p32, a, &sign, &m, &exp, &cls, &can);
	fill_info(info, sign, cls, can, &m, exp);
}

void __c23_bid64_decode(__c23_dfp_info_t *info, __c23_bid64_t a)
{
	int sign, cls, can;
	dfp_bn_t m;
	long long exp;

	dfp_decode64(&dfp_p64, a, &sign, &m, &exp, &cls, &can);
	fill_info(info, sign, cls, can, &m, exp);
}

void __c23_bid128_decode(__c23_dfp_info_t *info, const __c23_bid128_t *a)
{
	int sign, cls, can;
	dfp_bn_t m;
	long long exp;

	dfp_decode128(&dfp_p128, a->lo, a->hi, &sign, &m, &exp, &cls, &can);
	fill_info(info, sign, cls, can, &m, exp);
}

/* ---- public: encode ------------------------------------------------------ */

static void enc_common(int sign, int cls, const char *digits, long long exp,
                       dfp_bn_t *m, int *zcls, long long *zexp)
{
	int n = s_len(digits);

	if (cls >= 2) {
		*zcls = cls;
		return;
	}
	if (n == 0 || (n == 1 && digits[0] == '0')) {
		*zcls = 0;
		*zexp = 0;
		dfp_bn_zero(m);
		return;
	}
	dfp_bn_from_dec(m, digits, n);
	*zcls = 1;
	*zexp = exp;
}

__c23_bid32_t __c23_bid32_encode(int sign, int cls, const char *digits, long long exp)
{
	dfp_bn_t m;
	int zcls;
	long long zexp;

	enc_common(sign, cls, digits, exp, &m, &zcls, &zexp);
	if (zcls >= 2)
		return dfp_nan32(sign, cls == 4, 0);
	if (zcls == 0)
		return dfp_pack32(&dfp_p32, sign, &m, 0);
	if (dfp_bn_digits(&m) > dfp_p32.p) {
		int c2, fl = 0;
		dfp_bn_t m2;
		long long e2;
		dfp_round(&dfp_p32, sign, &m, zexp, 0, 0, 0, &c2, &m2, &e2, &fl);
		if (fl)
			feraiseexcept(fl);
		if (c2 == 2)
			return inf32(sign);
		return dfp_pack32(&dfp_p32, sign, &m2, e2);
	}
	return dfp_pack32(&dfp_p32, sign, &m, zexp);
}

__c23_bid64_t __c23_bid64_encode(int sign, int cls, const char *digits, long long exp)
{
	dfp_bn_t m;
	int zcls;
	long long zexp;

	enc_common(sign, cls, digits, exp, &m, &zcls, &zexp);
	if (zcls >= 2)
		return dfp_nan64(sign, cls == 4, 0);
	if (zcls == 0)
		return dfp_pack64(&dfp_p64, sign, &m, 0);
	{
		int c2, fl = 0;
		dfp_bn_t m2;
		long long e2;
		dfp_round(&dfp_p64, sign, &m, zexp, 0, 0, 0, &c2, &m2, &e2, &fl);
		if (fl)
			feraiseexcept(fl);
		if (c2 == 2)
			return inf64(sign);
		return dfp_pack64(&dfp_p64, sign, &m2, e2);
	}
}

void __c23_bid128_encode(__c23_bid128_t *out, int sign, int cls, const char *digits,
                         long long exp)
{
	dfp_bn_t m;
	int zcls;
	long long zexp;
	uint64_t lo, hi;

	enc_common(sign, cls, digits, exp, &m, &zcls, &zexp);
	if (zcls >= 2) {
		dfp_nan128(&lo, &hi, sign, cls == 4, 0, 0);
	} else if (zcls == 0) {
		dfp_pack128(&dfp_p128, sign, &m, 0, &lo, &hi);
	} else {
		dfp_bn_t m2;
		long long e2;
		int c2, fl = 0;
		dfp_round(&dfp_p128, sign, &m, zexp, 0, 0, 0, &c2, &m2, &e2, &fl);
		if (fl)
			feraiseexcept(fl);
		if (c2 == 2) {
			lo = 0;
			hi = (uint64_t)sign << 63 | 0x7800000000000000ull;
		} else {
			dfp_pack128(&dfp_p128, sign, &m2, e2, &lo, &hi);
		}
	}
	out->lo = lo;
	out->hi = hi;
}

/* ---- public: from_str ---------------------------------------------------- */

uint32_t __c23_bid32_from_str(const char *s, char **endptr)
{
	const char *end;
	struct parsed_num r;
	int cls, fl = 0;
	dfp_bn_t m, z;
	long long exp;

	parse_num(s, &end, &r);
	if (!r.ok) {
		if (endptr)
			*endptr = (char *)s;
		dfp_bn_zero(&z);
		return dfp_pack32(&dfp_p32, 0, &z, 0);
	}
	if (endptr)
		*endptr = (char *)end;
	if (r.cls == 2)
		return inf32(r.sign);
	if (r.cls == 3)
		return dfp_nan32(r.sign, 0, 0);
	str_result(&r, &dfp_p32, &cls, &m, &exp, &fl);
	if (fl)
		feraiseexcept(fl);
	str_errno(fl);
	if (cls == 2)
		return inf32(r.sign);
	return dfp_pack32(&dfp_p32, r.sign, &m, exp);
}

uint64_t __c23_bid64_from_str(const char *s, char **endptr)
{
	const char *end;
	struct parsed_num r;
	int cls, fl = 0;
	dfp_bn_t m, z;
	long long exp;

	parse_num(s, &end, &r);
	if (!r.ok) {
		if (endptr)
			*endptr = (char *)s;
		dfp_bn_zero(&z);
		return dfp_pack64(&dfp_p64, 0, &z, 0);
	}
	if (endptr)
		*endptr = (char *)end;
	if (r.cls == 2)
		return inf64(r.sign);
	if (r.cls == 3)
		return dfp_nan64(r.sign, 0, 0);
	str_result(&r, &dfp_p64, &cls, &m, &exp, &fl);
	if (fl)
		feraiseexcept(fl);
	str_errno(fl);
	if (cls == 2)
		return inf64(r.sign);
	return dfp_pack64(&dfp_p64, r.sign, &m, exp);
}


void __c23_bid128_from_str(__c23_bid128_t *out, const char *s, char **endptr)
{
	const char *end;
	struct parsed_num r;
	int cls, fl = 0;
	dfp_bn_t m, z;
	long long exp;
	uint64_t lo, hi;

	parse_num(s, &end, &r);
	if (!r.ok) {
		if (endptr)
			*endptr = (char *)s;
		dfp_bn_zero(&z);
		dfp_pack128(&dfp_p128, 0, &z, 0, &lo, &hi);
		out->lo = lo;
		out->hi = hi;
		return;
	}
	if (endptr)
		*endptr = (char *)end;	/* FIX-P2-MAN103: set on success like bid32/bid64 */
	if (r.cls == 2) {
		lo = 0;
		hi = (unsigned long long)r.sign << 63 | 0x7800000000000000ull;
		out->lo = lo;
		out->hi = hi;
		return;
	}
	if (r.cls == 3) {
		dfp_nan128(&lo, &hi, r.sign, 0, 0, 0);
		out->lo = lo;
		out->hi = hi;
		return;
	}
	str_result(&r, &dfp_p128, &cls, &m, &exp, &fl);
	if (fl)
		feraiseexcept(fl);
	str_errno(fl);
	if (cls == 2) {
		lo = 0;
		hi = (unsigned long long)r.sign << 63 | 0x7800000000000000ull;
		out->lo = lo;
		out->hi = hi;
		return;
	}
	dfp_pack128(&dfp_p128, r.sign, &m, exp, &lo, &hi);
	out->lo = lo;
	out->hi = hi;
}

/* ---- quantum (exponent) ops ---------------------------------------------- */

static long long q_exp(int cls, long long exp)
{
	return cls <= 1 ? exp : 0;
}

long long __c23_bid32_quantum(__c23_bid32_t a)
{
	int sa, ca, ka;
	dfp_bn_t ma;
	long long ea;

	dfp_decode32(&dfp_p32, a, &sa, &ma, &ea, &ca, &ka);
	return q_exp(ca, ea);
}

long long __c23_bid32_llquantexp(__c23_bid32_t a)
{
	return __c23_bid32_quantum(a);
}

int __c23_bid32_samequantum(__c23_bid32_t a, __c23_bid32_t b)
{
	int sa, ca, ka, sb, cb, kb;
	dfp_bn_t ma, mb;
	long long ea, eb;

	dfp_decode32(&dfp_p32, a, &sa, &ma, &ea, &ca, &ka);
	dfp_decode32(&dfp_p32, b, &sb, &mb, &eb, &cb, &kb);
	(void)sa;
	(void)ka;
	(void)sb;
	(void)kb;
	if (ca >= 2 || cb >= 2)
		return ca == 2 && cb == 2;
	return ea == eb;
}

long long __c23_bid64_quantum(__c23_bid64_t a)
{
	int sa, ca, ka;
	dfp_bn_t ma;
	long long ea;

	dfp_decode64(&dfp_p64, a, &sa, &ma, &ea, &ca, &ka);
	return q_exp(ca, ea);
}

long long __c23_bid64_llquantexp(__c23_bid64_t a)
{
	return __c23_bid64_quantum(a);
}

int __c23_bid64_samequantum(__c23_bid64_t a, __c23_bid64_t b)
{
	int sa, ca, ka, sb, cb, kb;
	dfp_bn_t ma, mb;
	long long ea, eb;

	dfp_decode64(&dfp_p64, a, &sa, &ma, &ea, &ca, &ka);
	dfp_decode64(&dfp_p64, b, &sb, &mb, &eb, &cb, &kb);
	(void)sa;
	(void)ka;
	(void)sb;
	(void)kb;
	if (ca >= 2 || cb >= 2)
		return ca == 2 && cb == 2;
	return ea == eb;
}

long long __c23_bid128_quantum(const __c23_bid128_t *a)
{
	int sa, ca, ka;
	dfp_bn_t ma;
	long long ea;

	dfp_decode128(&dfp_p128, a->lo, a->hi, &sa, &ma, &ea, &ca, &ka);
	return q_exp(ca, ea);
}

long long __c23_bid128_llquantexp(const __c23_bid128_t *a)
{
	return __c23_bid128_quantum(a);
}

int __c23_bid128_samequantum(const __c23_bid128_t *a, const __c23_bid128_t *b)
{
	int sa, ca, ka, sb, cb, kb;
	dfp_bn_t ma, mb;
	long long ea, eb;

	dfp_decode128(&dfp_p128, a->lo, a->hi, &sa, &ma, &ea, &ca, &ka);
	dfp_decode128(&dfp_p128, b->lo, b->hi, &sb, &mb, &eb, &cb, &kb);
	(void)sa;
	(void)ka;
	(void)sb;
	(void)kb;
	if (ca >= 2 || cb >= 2)
		return ca == 2 && cb == 2;
	return ea == eb;
}

__c23_bid32_t __c23_bid32_quantize(__c23_bid32_t a, __c23_bid32_t b)
{
	int sa, ca, ka, sb, cb, kb;
	dfp_bn_t ma, mb, q, rem, t;
	long long ea, eb;

	dfp_decode32(&dfp_p32, a, &sa, &ma, &ea, &ca, &ka);
	dfp_decode32(&dfp_p32, b, &sb, &mb, &eb, &cb, &kb);
	(void)sb;
	(void)ka;
	(void)kb;
	(void)mb;
	if (ca >= 2) {
		if (ca == 2) {
			if (cb == 2)
				return inf32(sa);
			feraiseexcept(FE_INVALID);
			return dfp_nan32(0, 0, 0);
		}
		if (ca == 4)
			feraiseexcept(FE_INVALID);
		return dfp_nan32(sa, ca == 4, 0);
	}
	if (cb >= 2) {
		if (cb == 2) {
			feraiseexcept(FE_INVALID);
			return dfp_nan32(0, 0, 0);
		}
		if (cb == 4)
			feraiseexcept(FE_INVALID);
		return dfp_nan32(sb, cb == 4, 0);
	}
	if (ea >= eb) {
		dfp_bn_mul_pow10(&q, &ma, (int)(ea - eb));
		if (dfp_bn_digits(&q) > dfp_p32.p) {
			feraiseexcept(FE_INVALID);
			return dfp_nan32(0, 0, 0);
		}
	} else {
		dfp_bn_pow10(&t, (int)(eb - ea));
		dfp_bn_divmod(&q, &rem, &ma, &t);
		if (!dfp_bn_is_zero(&rem)) {
			dfp_bn_t t2;
			int cmp, inc = 0;

			feraiseexcept(FE_INEXACT);
			dfp_bn_add(&t2, &rem, &rem);
			cmp = dfp_bn_cmp(&t2, &t);
			switch (dfp_roundmode()) {
			case 0:
				inc = cmp > 0 || (cmp == 0 && (q.d[0] & 1u));
				break;
			case 4:
				inc = cmp >= 0;
				break;
			case 1:
				inc = sa;
				break;
			case 2:
				inc = !sa;
				break;
			default:
				inc = 0;
				break;
			}
			if (inc)
				dfp_bn_add_u32(&q, 1u);
		}
	}
	return dfp_pack32(&dfp_p32, sa, &q, eb);
}

__c23_bid64_t __c23_bid64_quantize(__c23_bid64_t a, __c23_bid64_t b)
{
	int sa, ca, ka, sb, cb, kb;
	dfp_bn_t ma, mb, q, rem, t;
	long long ea, eb;

	dfp_decode64(&dfp_p64, a, &sa, &ma, &ea, &ca, &ka);
	dfp_decode64(&dfp_p64, b, &sb, &mb, &eb, &cb, &kb);
	(void)sb;
	(void)ka;
	(void)kb;
	(void)mb;
	if (ca >= 2) {
		if (ca == 2) {
			if (cb == 2)
				return inf64(sa);
			feraiseexcept(FE_INVALID);
			return dfp_nan64(0, 0, 0);
		}
		if (ca == 4)
			feraiseexcept(FE_INVALID);
		return dfp_nan64(sa, ca == 4, 0);
	}
	if (cb >= 2) {
		if (cb == 2) {
			feraiseexcept(FE_INVALID);
			return dfp_nan64(0, 0, 0);
		}
		if (cb == 4)
			feraiseexcept(FE_INVALID);
		return dfp_nan64(sb, cb == 4, 0);
	}
	if (ea >= eb) {
		dfp_bn_mul_pow10(&q, &ma, (int)(ea - eb));
		if (dfp_bn_digits(&q) > dfp_p64.p) {
			feraiseexcept(FE_INVALID);
			return dfp_nan64(0, 0, 0);
		}
	} else {
		dfp_bn_pow10(&t, (int)(eb - ea));
		dfp_bn_divmod(&q, &rem, &ma, &t);
		if (!dfp_bn_is_zero(&rem)) {
			dfp_bn_t t2;
			int cmp, inc = 0;

			feraiseexcept(FE_INEXACT);
			dfp_bn_add(&t2, &rem, &rem);
			cmp = dfp_bn_cmp(&t2, &t);
			switch (dfp_roundmode()) {
			case 0:
				inc = cmp > 0 || (cmp == 0 && (q.d[0] & 1u));
				break;
			case 4:
				inc = cmp >= 0;
				break;
			case 1:
				inc = sa;
				break;
			case 2:
				inc = !sa;
				break;
			default:
				inc = 0;
				break;
			}
			if (inc)
				dfp_bn_add_u32(&q, 1u);
		}
	}
	return dfp_pack64(&dfp_p64, sa, &q, eb);
}

void __c23_bid128_quantize(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b)
{
	int sa, ca, ka, sb, cb, kb;
	dfp_bn_t ma, mb, q, rem, t;
	long long ea, eb;
	uint64_t lo, hi;

	dfp_decode128(&dfp_p128, a->lo, a->hi, &sa, &ma, &ea, &ca, &ka);
	dfp_decode128(&dfp_p128, b->lo, b->hi, &sb, &mb, &eb, &cb, &kb);
	(void)sb;
	(void)ka;
	(void)kb;
	(void)mb;
	if (ca >= 2) {
		if (ca == 2) {
			if (cb == 2) {
				out->lo = 0;
				out->hi = (uint64_t)sa << 63 | 0x7800000000000000ull;
			} else {
				feraiseexcept(FE_INVALID);
				dfp_nan128(&lo, &hi, 0, 0, 0, 0);
			}
			return;
		}
		if (ca == 4)
			feraiseexcept(FE_INVALID);
		dfp_nan128(&lo, &hi, sa, ca == 4, 0, 0);
		out->lo = lo;
		out->hi = hi;
		return;
	}
	if (cb >= 2) {
		if (cb == 2) {
			feraiseexcept(FE_INVALID);
			dfp_nan128(&lo, &hi, 0, 0, 0, 0);
		} else if (cb == 4) {
			feraiseexcept(FE_INVALID);
			dfp_nan128(&lo, &hi, sb, 1, 0, 0);
		} else {
			dfp_nan128(&lo, &hi, sb, 0, 0, 0);
		}
		out->lo = lo;
		out->hi = hi;
		return;
	}
	if (ea >= eb) {
		dfp_bn_mul_pow10(&q, &ma, (int)(ea - eb));
		if (dfp_bn_digits(&q) > dfp_p128.p) {
			feraiseexcept(FE_INVALID);
			dfp_nan128(&lo, &hi, 0, 0, 0, 0);
			out->lo = lo;
			out->hi = hi;
			return;
		}
	} else {
		dfp_bn_pow10(&t, (int)(eb - ea));
		dfp_bn_divmod(&q, &rem, &ma, &t);
		if (!dfp_bn_is_zero(&rem)) {
			dfp_bn_t t2;
			int cmp, inc = 0;

			feraiseexcept(FE_INEXACT);
			dfp_bn_add(&t2, &rem, &rem);
			cmp = dfp_bn_cmp(&t2, &t);
			switch (dfp_roundmode()) {
			case 0:
				inc = cmp > 0 || (cmp == 0 && (q.d[0] & 1u));
				break;
			case 4:
				inc = cmp >= 0;
				break;
			case 1:
				inc = sa;
				break;
			case 2:
				inc = !sa;
				break;
			default:
				inc = 0;
				break;
			}
			if (inc)
				dfp_bn_add_u32(&q, 1u);
		}
	}
	dfp_pack128(&dfp_p128, sa, &q, eb, &lo, &hi);
	out->lo = lo;
	out->hi = hi;
}
