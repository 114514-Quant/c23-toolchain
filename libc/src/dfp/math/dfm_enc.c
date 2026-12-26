#ifdef __DEC32_MANT_DIG__
/* dfm_enc.c — decimal <math.h> encoding functions (PH3-DFP-MATH):
 * nandN, canonicalizedN, totalorder/totalordermag, getpayloaddN,
 * setpayloaddN/setpayloadsigdN, encodedecdN/decodedecdN (IEEE 754-2008
 * DPD interchange encoding) and encodebindN/decodebindN (raw BID bytes).
 *
 * The runtime stores BID bitstrings; the DPD conversion here is
 * self-contained (combination field + 10-bit declets).  The byte buffers
 * are little-endian: buf[0] holds bits 7..0 of the encoding. */
#include <string.h>
#include "dfp_math.h"

/* ---- DPD declets ---------------------------------------------------------- */

/* Encode one 3-digit group (d2 d1 d0, each 0..9) into 10 bits.
 * Digit bits: d2 = abc, d1 = efg, d0 = hij (a/e/h the MSBs). */
static unsigned dpd_enc3(unsigned d2, unsigned d1, unsigned d0)
{
	unsigned a = (d2 >> 2) & 1u, b = (d2 >> 1) & 1u, c = d2 & 1u;
	unsigned e = (d1 >> 2) & 1u, f = (d1 >> 1) & 1u, g = d1 & 1u;
	unsigned h = (d0 >> 2) & 1u, i = (d0 >> 1) & 1u, j = d0 & 1u;

	if (d2 < 8 && d1 < 8 && d0 < 8)             /* a b c e f g 0 h i j */
		return (a << 9) | (b << 8) | (c << 7) | (e << 6) | (f << 5) |
		       (g << 4) | (h << 2) | (i << 1) | j;
	if (d2 < 8 && d1 < 8)                       /* a b c e f g 1 0 0 j */
		return (a << 9) | (b << 8) | (c << 7) | (e << 6) | (f << 5) |
		       (g << 4) | (1u << 3) | j;
	if (d2 < 8 && d0 < 8)                       /* a b c h i g 1 0 1 j */
		return (a << 9) | (b << 8) | (c << 7) | (h << 6) | (i << 5) |
		       (g << 4) | (1u << 3) | (1u << 1) | j;
	if (d2 < 8)                                 /* a b c 1 0 g 1 1 1 j */
		return (a << 9) | (b << 8) | (c << 7) | (1u << 6) | (g << 4) |
		       (1u << 3) | (1u << 2) | (1u << 1) | j;
	if (d1 < 8 && d0 < 8)                       /* h i c e f g 1 1 0 j */
		return (h << 9) | (i << 8) | (c << 7) | (e << 6) | (f << 5) |
		       (g << 4) | (1u << 3) | (1u << 2) | j;
	if (d1 < 8)                                 /* e f c 0 1 g 1 1 1 j */
		return (e << 9) | (f << 8) | (c << 7) | (1u << 5) | (g << 4) |
		       (1u << 3) | (1u << 2) | (1u << 1) | j;
	if (d0 < 8)                                 /* h i c 0 0 g 1 1 1 j */
		return (h << 9) | (i << 8) | (c << 7) | (g << 4) |
		       (1u << 3) | (1u << 2) | (1u << 1) | j;
	/* 0 0 c 1 1 g 1 1 1 j */
	return (c << 7) | (1u << 6) | (1u << 5) | (g << 4) | (1u << 3) |
	       (1u << 2) | (1u << 1) | j;
}

/* Decode one declet into three decimal digits (inverse of dpd_enc3). */
static void dpd_dec3(unsigned v, unsigned *d2, unsigned *d1, unsigned *d0)
{
	unsigned p9 = (v >> 9) & 1u, p8 = (v >> 8) & 1u, p7 = (v >> 7) & 1u;
	unsigned p6 = (v >> 6) & 1u, p5 = (v >> 5) & 1u, p4 = (v >> 4) & 1u;
	unsigned p3 = (v >> 3) & 1u, p2 = (v >> 2) & 1u, p1 = (v >> 1) & 1u;
	unsigned p0 = v & 1u;

	if (!p3) {                          /* b c d e f g 0 h i j */
		*d2 = 4 * p9 + 2 * p8 + p7;
		*d1 = 4 * p6 + 2 * p5 + p4;
		*d0 = 4 * p2 + 2 * p1 + p0;
	} else if (!p2 && !p1) {            /* b c d e f g 1 0 0 j */
		*d2 = 4 * p9 + 2 * p8 + p7;
		*d1 = 4 * p6 + 2 * p5 + p4;
		*d0 = 8 + p0;
	} else if (!p2) {                   /* b c d h i g 1 0 1 j */
		*d2 = 4 * p9 + 2 * p8 + p7;
		*d1 = 8 + p4;
		*d0 = 4 * p6 + 2 * p5 + p0;
	} else if (!p1) {                   /* h i c e f g 1 1 0 j */
		*d2 = 8 + p7;
		*d1 = 4 * p6 + 2 * p5 + p4;
		*d0 = 4 * p9 + 2 * p8 + p0;
	} else if (!p6 && !p5) {            /* h i c 0 0 g 1 1 1 j */
		*d2 = 8 + p7;
		*d1 = 8 + p4;
		*d0 = 4 * p9 + 2 * p8 + p0;
	} else if (!p6) {                   /* e f c 0 1 g 1 1 1 j */
		*d2 = 8 + p7;
		*d1 = 4 * p9 + 2 * p8 + p4;
		*d0 = 8 + p0;
	} else if (!p5) {                   /* a b c 1 0 g 1 1 1 j */
		*d2 = 4 * p9 + 2 * p8 + p7;
		*d1 = 8 + p4;
		*d0 = 8 + p0;
	} else {                            /* 0 0 c 1 1 g 1 1 1 j */
		*d2 = 8 + p7;
		*d1 = 8 + p4;
		*d0 = 8 + p0;
	}
}
/* ---- byte <-> bignum (little-endian) --------------------------------------- */

static void bn_from_bytes(dfp_bn_t *w, const unsigned char *buf, int nb)
{
	int i;
	dfp_bn_zero(w);
	for (i = nb - 1; i >= 0; i--) {
		dfp_bn_shl(w, w, 8);
		dfp_bn_add_u32(w, buf[i]);
	}
}

static void bn_to_bytes(unsigned char *buf, int nb, const dfp_bn_t *w)
{
	dfp_bn_t t;
	int i;
	dfp_bn_copy(&t, w);
	for (i = 0; i < nb; i++)
		buf[i] = (unsigned char)dfp_bn_divrem_u32(&t, &t, 256);
}

/* decimal digits of t (little-endian, exactly nd of them; t is destroyed) */
static void digits_of(dfp_bn_t *t, unsigned *dig, int nd)
{
	int i;
	for (i = 0; i < nd; i++)
		dig[i] = dfp_bn_divrem_u32(t, t, 10);
}

/* DPD-encode the nd-digit (nd = 3k) little-endian digit array into k
 * declets, dec[0] the most significant. */
static void declets_from(const unsigned *dig, int nd, unsigned *dec)
{
	int j, k = nd / 3;
	for (j = 0; j < k; j++)
		dec[j] = dpd_enc3(dig[nd - 1 - 3 * j], dig[nd - 2 - 3 * j],
		                  dig[nd - 3 - 3 * j]);
}

/* Assemble: sign | comb(5) | expcont(ebits-2) | declets(10k). */
static void assemble(dfp_bn_t *w, int bits, int ebits, unsigned comb,
                     unsigned ec, const unsigned *dec, int k, int sign)
{
	dfp_bn_t t;
	int i;
	dfp_bn_set_u64(w, ((uint64_t)comb << (ebits - 2)) | ec);
	dfp_bn_shl(w, w, 10 * k);
	for (i = 0; i < k; i++) {
		dfp_bn_set_u32(&t, dec[i]);
		dfp_bn_shl(&t, &t, 10 * (k - 1 - i));
		dfp_bn_add(w, w, &t);
	}
	if (sign) {
		dfp_bn_set_u32(&t, 1);
		dfp_bn_shl(&t, &t, bits - 1);
		dfp_bn_add(w, w, &t);
	}
}

/* DPD-encode the NaN carried by *v (payload taken from the BID bits). */
static void nan_dpd(int bits, dfp_bn_t *w, const dfnum_t *v)
{
	const dfp_params_t *pm = dfm_pm(bits);
	int n = pm->p - 1;
	unsigned dig[33], dec[11];
	dfp_bn_t t, lo;

	if (bits == 128) {
		dfp_bn_set_u64(&t, v->nhi & 0x0000ffffffffffffull);
		dfp_bn_shl(&t, &t, 64);
		dfp_bn_set_u64(&lo, v->nlo);
		dfp_bn_add(&t, &t, &lo);
	} else {
		dfp_bn_set_u64(&t, bits == 32 ? (v->nlo & 0x00ffffffull)
		                              : (v->nlo & 0x00ffffffffffffull));
	}
	digits_of(&t, dig, n);
	declets_from(dig, n, dec);
	assemble(w, bits, pm->ebits, 0x1fu,
	         v->cls == 4 ? (1u << (pm->ebits - 3)) : 0u, dec, n / 3,
	         v->sign);
}

/* DPD-encode a finite value (cls 0 or 1). */
/* DPD-encode a finite value (cls 0 or 1). */
static void finite_dpd(int bits, dfp_bn_t *w, const dfnum_t *v)
{
	const dfp_params_t *pm = dfm_pm(bits);
	int p = pm->p, k = (p - 1) / 3;
	unsigned dig[34], dec[11], lead, comb, ec, emsb;
	long long ef, emaxf = (long long)(3u << (pm->ebits - 2)) - 1;
	dfp_bn_t cp;

	/* IEEE 754-2008 3.5.2: the exponent field holds E = Q + bias
	 * directly and the coefficient is encoded unpadded, so the
	 * quantum exponent survives the round trip. */
	ef = v->exp + pm->bias;
	if (ef < 0)
		ef = 0;                          /* defensive; inputs are valid */
	if (ef > emaxf)
		ef = emaxf;
	emsb = (unsigned)(ef >> (pm->ebits - 2));
	ec = (unsigned)ef & ((1u << (pm->ebits - 2)) - 1u);
	dfp_bn_copy(&cp, &v->m);
	digits_of(&cp, dig, p);
	declets_from(dig, p - 1, dec);
	lead = dig[p - 1];
	if (lead < 8)
		comb = (emsb << 3) | lead;
	else
		comb = 0x18u | (emsb << 1) | (lead & 1u);
	assemble(w, bits, pm->ebits, comb, ec, dec, k, v->sign);
}

/* Full DPD encode of a decoded value. */
static void dpd_encode(int bits, dfp_bn_t *w, const dfnum_t *v)
{
	if (v->cls == 2) {                   /* infinity */
		unsigned dec[11] = {0};
		assemble(w, bits, dfm_pm(bits)->ebits, 0x1eu, 0u, dec,
		         (dfm_pm(bits)->p - 1) / 3, v->sign);
	} else if (v->cls >= 3) {
		nan_dpd(bits, w, v);
	} else {
		finite_dpd(bits, w, v);
	}
}

/* Decode a DPD bitstring into a decoded value. */
static void dpd_decode(int bits, dfnum_t *v, const dfp_bn_t *w)
{
	const dfp_params_t *pm = dfm_pm(bits);
	int k = (pm->p - 1) / 3, i, j, sign = 0, sticky;
	unsigned comb, ec, dec[11], dig[34];
	dfp_bn_t top, m2, rest, cc, cc2, pl;

	v->sign = 0;
	v->cls = 1;
	v->can = 1;
	v->nlo = 0;
	v->nhi = 0;
	v->exp = 0;
	dfp_bn_zero(&v->m);

	dfp_bn_set_u32(&top, 1);
	dfp_bn_shl(&top, &top, bits - 1);
	if (dfp_bn_cmp(w, &top) >= 0) {
		sign = 1;
		dfp_bn_sub(&m2, w, &top);
	} else {
		dfp_bn_copy(&m2, w);
	}
	/* comb = m2 >> (bits-6); rest = m2 mod 2^(bits-6) */
	dfp_bn_shr(&cc, &m2, bits - 6, &sticky);
	comb = (unsigned)dfp_bn_get_u64(&cc);
	dfp_bn_copy(&top, &cc);
	dfp_bn_shl(&top, &top, bits - 6);
	dfp_bn_sub(&rest, &m2, &top);
	/* ec = rest >> 10k; cc = rest mod 2^10k */
	dfp_bn_shr(&cc, &rest, 10 * k, &sticky);
	ec = (unsigned)dfp_bn_get_u64(&cc);
	dfp_bn_copy(&cc2, &cc);
	dfp_bn_shl(&cc2, &cc2, 10 * k);
	dfp_bn_sub(&cc, &rest, &cc2);

	if (comb == 0x1eu) {                 /* infinity */
		v->cls = 2;
		v->sign = sign;
		return;
	}
	if (comb == 0x1fu) {                 /* NaN */
		int snan = (ec >> (pm->ebits - 3)) != 0;
		uint64_t plo, phi;

		v->sign = sign ? 1 : 0;
		v->cls = snan ? 4 : 3;
		/* declets -> decimal digits (little-endian) */
		dfp_bn_copy(&cc2, &cc);
		for (j = k - 1; j >= 0; j--) {
			dec[j] = (unsigned)(dfp_bn_get_u64(&cc2) & 0x3ffu);
			dfp_bn_shr(&cc2, &cc2, 10, &sticky);
		}
		for (j = 0; j < k; j++)
			dpd_dec3(dec[j], &dig[3 * k - 1 - 3 * j],
			         &dig[3 * k - 2 - 3 * j],
			         &dig[3 * k - 3 - 3 * j]);
		dfp_bn_zero(&pl);
		for (i = 3 * k - 1; i >= 0; i--) {
			dfp_bn_mul_u32(&pl, &pl, 10);
			dfp_bn_add_u32(&pl, dig[i]);
		}
		if (bits == 32) {
			plo = dfp_nan32(sign, snan,
			                (uint32_t)dfp_bn_get_u64(&pl));
			v->nlo = plo;
			v->nhi = 0;
		} else if (bits == 64) {
			v->nlo = dfp_nan64(sign, snan,
			                   dfp_bn_get_u64(&pl));
			v->nhi = 0;
		} else {
			dfp_bn_copy(&cc2, &pl);
			dfp_bn_shr(&cc2, &cc2, 64, &sticky);
			phi = dfp_bn_get_u64(&cc2) & 0x0000ffffffffffffull;
			plo = dfp_bn_get_u64(&pl);
			v->nlo = plo;
			v->nhi = (sign ? 0x8000000000000000ull : 0ull) |
			         (snan ? 0x7e00000000000000ull : 0x7c00000000000000ull) | phi;
		}
		return;
	}
	/* finite */
	{
		unsigned emsb, lead;
		long long e;

		if (comb < 0x18u) {          /* leading digit 0-7: emsb = comb>>3 */
			emsb = comb >> 3;
			lead = comb & 7u;
		} else {
			emsb = (comb >> 1) & 3u;
			lead = 8u + (comb & 1u);
		}
		dfp_bn_copy(&cc2, &cc);
		for (j = k - 1; j >= 0; j--) {
			dec[j] = (unsigned)(dfp_bn_get_u64(&cc2) & 0x3ffu);
			dfp_bn_shr(&cc2, &cc2, 10, &sticky);
		}
		for (j = 0; j < k; j++)
			dpd_dec3(dec[j], &dig[3 * k - 1 - 3 * j],
			         &dig[3 * k - 2 - 3 * j],
			         &dig[3 * k - 3 - 3 * j]);
		dfp_bn_zero(&pl);
		for (i = 3 * k - 1; i >= 0; i--) {
			dfp_bn_mul_u32(&pl, &pl, 10);
			dfp_bn_add_u32(&pl, dig[i]);
		}
		dfp_bn_set_u32(&v->m, lead);
		dfp_bn_mul_pow10(&v->m, &v->m, 3 * k);
		dfp_bn_add(&v->m, &v->m, &pl);
		e = (long long)emsb << (pm->ebits - 2) | (long long)ec;
		v->exp = e ? e - pm->bias : -pm->bias;
	}
	v->sign = sign;
}

/* ---- NaN payload helpers -------------------------------------------------- */

/* The integer payload carried by a NaN (from the BID bitstring). */
static void nan_payload(int bits, const dfnum_t *v, dfp_bn_t *pl)
{
	dfp_bn_t t;

	if (bits == 128) {
		dfp_bn_set_u64(pl, v->nhi & 0x0000ffffffffffffull);
		dfp_bn_shl(pl, pl, 64);
		dfp_bn_set_u64(&t, v->nlo);
		dfp_bn_add(pl, pl, &t);
	} else {
		dfp_bn_set_u64(pl, bits == 32 ? (v->nlo & 0x00ffffffull)
		                              : (v->nlo & 0x00ffffffffffffffull));
	}
}

/* Build a NaN decoded value carrying the integer payload in *pl. */
static void mk_nan(int bits, int sign, int snan, const dfp_bn_t *pl,
                   dfnum_t *r)
{
	dfp_bn_t t;
	int sticky;
	uint64_t phi;

	r->sign = sign;
	r->cls = snan ? 4 : 3;
	r->can = 1;
	r->exp = 0;
	r->nlo = 0;
	r->nhi = 0;
	dfp_bn_zero(&r->m);
	if (bits == 32) {
		r->nlo = dfp_nan32(sign, snan,
		                   (uint32_t)dfp_bn_get_u64(pl));
	} else if (bits == 64) {
		r->nlo = dfp_nan64(sign, snan, dfp_bn_get_u64(pl));
	} else {
		dfp_bn_copy(&t, pl);
		dfp_bn_shr(&t, &t, 64, &sticky);
		phi = dfp_bn_get_u64(&t) & 0x0000ffffffffffffull;
		r->nhi = (sign ? 0x8000000000000000ull : 0ull) |
		         (snan ? 0x7e00000000000000ull : 0x7c00000000000000ull) | phi;
		r->nlo = dfp_bn_get_u64(pl);
	}
}

/* Parse an n-char-sequence into a NaN payload (invalid or too large -> 0). */
static void nan_parse(int bits, dfnum_t *r, const char *s)
{
	const dfp_params_t *pm = dfm_pm(bits);
	dfp_bn_t w;
	int i, ok = 1, hex = 0;

	dfp_bn_zero(&w);
	if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
		hex = 1;
		for (i = 2; s[i]; i++) {
			char c = s[i];
			int d;

			if (c >= '0' && c <= '9')
				d = c - '0';
			else if (c >= 'a' && c <= 'f')
				d = c - 'a' + 10;
			else if (c >= 'A' && c <= 'F')
				d = c - 'A' + 10;
			else {
				ok = 0;
				break;
			}
			dfp_bn_shl(&w, &w, 4);
			dfp_bn_add_u32(&w, (uint32_t)d);
		}
	} else {
		int len = 0;

		for (i = 0; s[i]; i++) {
			if (s[i] < '0' || s[i] > '9') {
				ok = 0;
				break;
			}
			len++;
		}
		if (ok && (len == 0 || len > pm->p - 1))
			ok = 0;
		else if (ok)
			dfp_bn_from_dec(&w, s, len);
	}
	if (hex && ok && dfp_bn_digits(&w) > pm->p - 1)
		ok = 0;
	if (!ok)
		dfp_bn_zero(&w);
	mk_nan(bits, 0, 0, &w, r);
}

/* Three-way total-order comparison (mag: ignore signs). */
static int total_cmp3(int bits, const dfnum_t *av, const dfnum_t *bv, int mag)
{
	int sa = av->sign ? 0 : 1, sb = bv->sign ? 0 : 1;
	int ca, cb, c;

	if (!mag && sa != sb)
		return sa < sb ? -1 : 1;
	ca = av->cls == 2 ? 1 : av->cls == 4 ? 2 : av->cls == 3 ? 3 : 0;
	cb = bv->cls == 2 ? 1 : bv->cls == 4 ? 2 : bv->cls == 3 ? 3 : 0;
	if (ca != cb)
		c = ca < cb ? -1 : 1;
	else if (ca == 0) {
		c = dfm_magcmp(av, bv);
		if (!c && av->exp != bv->exp)
			c = av->exp < bv->exp ? -1 : 1;
	} else {
		dfp_bn_t pa, pb;

		nan_payload(bits, av, &pa);
		nan_payload(bits, bv, &pb);
		c = dfp_bn_cmp(&pa, &pb);
	}
	/* IEEE totalOrder: for same-sign negatives the magnitude order
	 * (including class and NaN payload order) is reversed. */
	if (!mag && av->sign && c)
		c = -c;
	return c;
}

int totalorderd32(const _Decimal32 *a, const _Decimal32 *b)
{
	uint64_t alo, ahi, blo, bhi;
	dfnum_t av, bv;

	dfm_get32(*a, &alo, &ahi);
	dfm_get32(*b, &blo, &bhi);
	dfm_decode(32, &av, alo, ahi);
	dfm_decode(32, &bv, blo, bhi);
	return total_cmp3(32, &av, &bv, 0) <= 0;
}

int totalordermagd32(const _Decimal32 *a, const _Decimal32 *b)
{
	uint64_t alo, ahi, blo, bhi;
	dfnum_t av, bv;

	dfm_get32(*a, &alo, &ahi);
	dfm_get32(*b, &blo, &bhi);
	dfm_decode(32, &av, alo, ahi);
	dfm_decode(32, &bv, blo, bhi);
	return total_cmp3(32, &av, &bv, 1) <= 0;
}

int canonicalized32(_Decimal32 *res, const _Decimal32 *x)
{
	uint64_t lo, hi;
	dfnum_t v;

	dfm_get32(*x, &lo, &hi);
	dfm_decode(32, &v, lo, hi);
	dfm_pack(32, &v, &lo, &hi);
	dfm_set32(res, lo, hi);
	return 0;
}

_Decimal32 nand32(const char *s)
{
	dfnum_t r;
	uint64_t lo, hi;
	_Decimal32 res;

	nan_parse(32, &r, s);
	dfm_pack(32, &r, &lo, &hi);
	dfm_set32(&res, lo, hi);
	return res;
}

void encodebind32(unsigned char buf[restrict static 4],
                  const _Decimal32 *restrict x)
{
	memcpy(buf, x, 4);
}

void decodebind32(_Decimal32 *restrict r,
                  const unsigned char buf[restrict static 4])
{
	memcpy(r, buf, 4);
}

void encodedecd32(unsigned char buf[restrict static 4],
                  const _Decimal32 *restrict x)
{
	uint64_t lo, hi;
	dfnum_t v;
	dfp_bn_t w;

	dfm_get32(*x, &lo, &hi);
	dfm_decode(32, &v, lo, hi);
	dpd_encode(32, &w, &v);
	bn_to_bytes(buf, 4, &w);
}

void decodedecd32(_Decimal32 *restrict r,
                  const unsigned char buf[restrict static 4])
{
	uint64_t lo, hi;
	dfnum_t v;
	dfp_bn_t w;

	bn_from_bytes(&w, buf, 4);
	dpd_decode(32, &v, &w);
	dfm_pack(32, &v, &lo, &hi);
	dfm_set32(r, lo, hi);
}

/* Validate a payload operand: nonnegative finite integer, < 10^(p-1). */
static int payload_check(int bits, const dfnum_t *v, dfp_bn_t *out)
{
	const dfp_params_t *pm = dfm_pm(bits);

	if (v->cls >= 2 || v->sign)
		return 0;
	dfp_bn_copy(out, &v->m);
	if (v->exp < 0) {
		long long k = -(long long)v->exp;
		int nd = dfp_bn_digits(&v->m);
		dfp_bn_t q, r, d;

		if (dfp_bn_is_zero(out))
			return 1;
		if (k >= nd)
			return 0;
		dfp_bn_pow10(&d, (int)k);
		dfp_bn_divmod(&q, &r, out, &d);
		if (!dfp_bn_is_zero(&r))
			return 0;
		dfp_bn_copy(out, &q);
	} else if (v->exp > 0) {
		if (v->exp + dfp_bn_digits(&v->m) > pm->p - 1)
			return 0;
		dfp_bn_mul_pow10(out, out, (int)v->exp);
	}
	return 1;
}

_Decimal32 getpayloadd32(const _Decimal32 *x)
{
	uint64_t lo, hi;
	dfnum_t v, r;
	_Decimal32 res;

	dfm_get32(*x, &lo, &hi);
	dfm_decode(32, &v, lo, hi);
	if (v.cls < 3) {
		dfm_zero(32, 0, &r);
	} else {
		nan_payload(32, &v, &r.m);
		r.sign = 0;
		r.cls = 1;
		r.can = 1;
		r.nlo = 0;
		r.nhi = 0;
		r.exp = 0;
	}
	dfm_pack(32, &r, &lo, &hi);
	dfm_set32(&res, lo, hi);
	return res;
}

int setpayloadd32(_Decimal32 *res, _Decimal32 payload)
{
	uint64_t lo, hi;
	dfnum_t pv, r;
	dfp_bn_t pl;

	dfm_get32(payload, &lo, &hi);
	dfm_decode(32, &pv, lo, hi);
	if (!payload_check(32, &pv, &pl)) {
		/* C23: invalid payload -> *res is +0, return nonzero. */
		dfm_zero(32, 0, &r);
		dfm_pack(32, &r, &lo, &hi);
		dfm_set32(res, lo, hi);
		return 1;
	}
	mk_nan(32, 0, 0, &pl, &r);
	dfm_pack(32, &r, &lo, &hi);
	dfm_set32(res, lo, hi);
	return 0;
}

int setpayloadsigd32(_Decimal32 *res, _Decimal32 payload)
{
	uint64_t lo, hi;
	dfnum_t pv, r;
	dfp_bn_t pl;

	dfm_get32(payload, &lo, &hi);
	dfm_decode(32, &pv, lo, hi);
	if (!payload_check(32, &pv, &pl)) {
		/* C23: invalid payload -> *res is +0, return nonzero. */
		dfm_zero(32, 0, &r);
		dfm_pack(32, &r, &lo, &hi);
		dfm_set32(res, lo, hi);
		return 1;
	}
	mk_nan(32, 0, 1, &pl, &r);
	dfm_pack(32, &r, &lo, &hi);
	dfm_set32(res, lo, hi);
	return 0;
}
_Decimal64 nand64(const char *s)
{
	dfnum_t r;
	uint64_t lo, hi;
	_Decimal64 res;

	nan_parse(64, &r, s);
	dfm_pack(64, &r, &lo, &hi);
	dfm_set64(&res, lo, hi);
	return res;
}

void encodebind64(unsigned char buf[restrict static 8],
                  const _Decimal64 *restrict x)
{
	memcpy(buf, x, 8);
}

void decodebind64(_Decimal64 *restrict r,
                  const unsigned char buf[restrict static 8])
{
	memcpy(r, buf, 8);
}

void encodedecd64(unsigned char buf[restrict static 8],
                  const _Decimal64 *restrict x)
{
	uint64_t lo, hi;
	dfnum_t v;
	dfp_bn_t w;

	dfm_get64(*x, &lo, &hi);
	dfm_decode(64, &v, lo, hi);
	dpd_encode(64, &w, &v);
	bn_to_bytes(buf, 8, &w);
}

void decodedecd64(_Decimal64 *restrict r,
                  const unsigned char buf[restrict static 8])
{
	uint64_t lo, hi;
	dfnum_t v;
	dfp_bn_t w;

	bn_from_bytes(&w, buf, 8);
	dpd_decode(64, &v, &w);
	dfm_pack(64, &v, &lo, &hi);
	dfm_set64(r, lo, hi);
}

_Decimal64 getpayloadd64(const _Decimal64 *x)
{
	uint64_t lo, hi;
	dfnum_t v, r;
	_Decimal64 res;

	dfm_get64(*x, &lo, &hi);
	dfm_decode(64, &v, lo, hi);
	if (v.cls < 3) {
		dfm_zero(64, 0, &r);
	} else {
		nan_payload(64, &v, &r.m);
		r.sign = 0;
		r.cls = 1;
		r.can = 1;
		r.nlo = 0;
		r.nhi = 0;
		r.exp = 0;
	}
	dfm_pack(64, &r, &lo, &hi);
	dfm_set64(&res, lo, hi);
	return res;
}

int setpayloadd64(_Decimal64 *res, _Decimal64 payload)
{
	uint64_t lo, hi;
	dfnum_t pv, r;
	dfp_bn_t pl;

	dfm_get64(payload, &lo, &hi);
	dfm_decode(64, &pv, lo, hi);
	if (!payload_check(64, &pv, &pl)) {
		/* C23: invalid payload -> *res is +0, return nonzero. */
		dfm_zero(64, 0, &r);
		dfm_pack(64, &r, &lo, &hi);
		dfm_set64(res, lo, hi);
		return 1;
	}
	mk_nan(64, 0, 0, &pl, &r);
	dfm_pack(64, &r, &lo, &hi);
	dfm_set64(res, lo, hi);
	return 0;
}

int setpayloadsigd64(_Decimal64 *res, _Decimal64 payload)
{
	uint64_t lo, hi;
	dfnum_t pv, r;
	dfp_bn_t pl;

	dfm_get64(payload, &lo, &hi);
	dfm_decode(64, &pv, lo, hi);
	if (!payload_check(64, &pv, &pl)) {
		/* C23: invalid payload -> *res is +0, return nonzero. */
		dfm_zero(64, 0, &r);
		dfm_pack(64, &r, &lo, &hi);
		dfm_set64(res, lo, hi);
		return 1;
	}
	mk_nan(64, 0, 1, &pl, &r);
	dfm_pack(64, &r, &lo, &hi);
	dfm_set64(res, lo, hi);
	return 0;
}
_Decimal128 nand128(const char *s)
{
	dfnum_t r;
	uint64_t lo, hi;
	_Decimal128 res;

	nan_parse(128, &r, s);
	dfm_pack(128, &r, &lo, &hi);
	dfm_set128(&res, lo, hi);
	return res;
}

void encodebind128(unsigned char buf[restrict static 16],
                  const _Decimal128 *restrict x)
{
	memcpy(buf, x, 16);
}

void decodebind128(_Decimal128 *restrict r,
                  const unsigned char buf[restrict static 16])
{
	memcpy(r, buf, 16);
}

void encodedecd128(unsigned char buf[restrict static 16],
                  const _Decimal128 *restrict x)
{
	uint64_t lo, hi;
	dfnum_t v;
	dfp_bn_t w;

	dfm_get128(*x, &lo, &hi);
	dfm_decode(128, &v, lo, hi);
	dpd_encode(128, &w, &v);
	bn_to_bytes(buf, 16, &w);
}

void decodedecd128(_Decimal128 *restrict r,
                  const unsigned char buf[restrict static 16])
{
	uint64_t lo, hi;
	dfnum_t v;
	dfp_bn_t w;

	bn_from_bytes(&w, buf, 16);
	dpd_decode(128, &v, &w);
	dfm_pack(128, &v, &lo, &hi);
	dfm_set128(r, lo, hi);
}

_Decimal128 getpayloadd128(const _Decimal128 *x)
{
	uint64_t lo, hi;
	dfnum_t v, r;
	_Decimal128 res;

	dfm_get128(*x, &lo, &hi);
	dfm_decode(128, &v, lo, hi);
	if (v.cls < 3) {
		dfm_zero(128, 0, &r);
	} else {
		nan_payload(128, &v, &r.m);
		r.sign = 0;
		r.cls = 1;
		r.can = 1;
		r.nlo = 0;
		r.nhi = 0;
		r.exp = 0;
	}
	dfm_pack(128, &r, &lo, &hi);
	dfm_set128(&res, lo, hi);
	return res;
}

int setpayloadd128(_Decimal128 *res, _Decimal128 payload)
{
	uint64_t lo, hi;
	dfnum_t pv, r;
	dfp_bn_t pl;

	dfm_get128(payload, &lo, &hi);
	dfm_decode(128, &pv, lo, hi);
	if (!payload_check(128, &pv, &pl)) {
		/* C23: invalid payload -> *res is +0, return nonzero. */
		dfm_zero(128, 0, &r);
		dfm_pack(128, &r, &lo, &hi);
		dfm_set128(res, lo, hi);
		return 1;
	}
	mk_nan(128, 0, 0, &pl, &r);
	dfm_pack(128, &r, &lo, &hi);
	dfm_set128(res, lo, hi);
	return 0;
}

int setpayloadsigd128(_Decimal128 *res, _Decimal128 payload)
{
	uint64_t lo, hi;
	dfnum_t pv, r;
	dfp_bn_t pl;

	dfm_get128(payload, &lo, &hi);
	dfm_decode(128, &pv, lo, hi);
	if (!payload_check(128, &pv, &pl)) {
		/* C23: invalid payload -> *res is +0, return nonzero. */
		dfm_zero(128, 0, &r);
		dfm_pack(128, &r, &lo, &hi);
		dfm_set128(res, lo, hi);
		return 1;
	}
	mk_nan(128, 0, 1, &pl, &r);
	dfm_pack(128, &r, &lo, &hi);
	dfm_set128(res, lo, hi);
	return 0;
}
int totalorderd64(const _Decimal64 *a, const _Decimal64 *b)
{
	uint64_t alo, ahi, blo, bhi;
	dfnum_t av, bv;

	dfm_get64(*a, &alo, &ahi);
	dfm_get64(*b, &blo, &bhi);
	dfm_decode(64, &av, alo, ahi);
	dfm_decode(64, &bv, blo, bhi);
	return total_cmp3(64, &av, &bv, 0) <= 0;
}

int totalordermagd64(const _Decimal64 *a, const _Decimal64 *b)
{
	uint64_t alo, ahi, blo, bhi;
	dfnum_t av, bv;

	dfm_get64(*a, &alo, &ahi);
	dfm_get64(*b, &blo, &bhi);
	dfm_decode(64, &av, alo, ahi);
	dfm_decode(64, &bv, blo, bhi);
	return total_cmp3(64, &av, &bv, 1) <= 0;
}

int canonicalized64(_Decimal64 *res, const _Decimal64 *x)
{
	uint64_t lo, hi;
	dfnum_t v;

	dfm_get64(*x, &lo, &hi);
	dfm_decode(64, &v, lo, hi);
	dfm_pack(64, &v, &lo, &hi);
	dfm_set64(res, lo, hi);
	return 0;
}

int totalorderd128(const _Decimal128 *a, const _Decimal128 *b)
{
	uint64_t alo, ahi, blo, bhi;
	dfnum_t av, bv;

	dfm_get128(*a, &alo, &ahi);
	dfm_get128(*b, &blo, &bhi);
	dfm_decode(128, &av, alo, ahi);
	dfm_decode(128, &bv, blo, bhi);
	return total_cmp3(128, &av, &bv, 0) <= 0;
}

int totalordermagd128(const _Decimal128 *a, const _Decimal128 *b)
{
	uint64_t alo, ahi, blo, bhi;
	dfnum_t av, bv;

	dfm_get128(*a, &alo, &ahi);
	dfm_get128(*b, &blo, &bhi);
	dfm_decode(128, &av, alo, ahi);
	dfm_decode(128, &bv, blo, bhi);
	return total_cmp3(128, &av, &bv, 1) <= 0;
}

int canonicalized128(_Decimal128 *res, const _Decimal128 *x)
{
	uint64_t lo, hi;
	dfnum_t v;

	dfm_get128(*x, &lo, &hi);
	dfm_decode(128, &v, lo, hi);
	dfm_pack(128, &v, &lo, &hi);
	dfm_set128(res, lo, hi);
	return 0;
}
#endif
