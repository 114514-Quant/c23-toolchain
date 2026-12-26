/* dfp_bignum.c — fixed-capacity little-endian u32 bignum for the BID runtime.
 * Capacity DFP_BN_MAX limbs (23040 bits) covers every intermediate: the
 * widest is a bid128 coefficient scaled by 10^6176 (~20500 bits) in the
 * decimal->binary conversions.  Arithmetic paths use a handful of limbs;
 * all ops work on the active length only. */
#include "dfp_core.h"

void dfp_bn_zero(dfp_bn_t *x)
{
	x->n = 0;
}

void dfp_bn_set_u32(dfp_bn_t *x, uint32_t v)
{
	if (v) { x->d[0] = v; x->n = 1; }
	else x->n = 0;
}

void dfp_bn_set_u64(dfp_bn_t *x, uint64_t v)
{
	if (!v) { x->n = 0; return; }
	x->d[0] = (uint32_t)v;
	x->d[1] = (uint32_t)(v >> 32);
	x->n = x->d[1] ? 2 : 1;
}

void dfp_bn_copy(dfp_bn_t *r, const dfp_bn_t *a)
{
	int i;
	for (i = 0; i < a->n; i++) r->d[i] = a->d[i];
	r->n = a->n;
}

uint64_t dfp_bn_get_u64(const dfp_bn_t *a)
{
	uint64_t v = a->n > 0 ? a->d[0] : 0;
	if (a->n > 1) v |= (uint64_t)a->d[1] << 32;
	return v;
}

int dfp_bn_is_zero(const dfp_bn_t *a)
{
	return a->n == 0;
}

int dfp_bn_cmp(const dfp_bn_t *a, const dfp_bn_t *b)
{
	int i;
	if (a->n != b->n) return a->n < b->n ? -1 : 1;
	for (i = a->n - 1; i >= 0; i--)
		if (a->d[i] != b->d[i]) return a->d[i] < b->d[i] ? -1 : 1;
	return 0;
}

void dfp_bn_add(dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b)
{
	int n = a->n > b->n ? a->n : b->n, i;
	uint64_t carry = 0;
	for (i = 0; i < n; i++) {
		uint64_t s = carry;
		if (i < a->n) s += a->d[i];
		if (i < b->n) s += b->d[i];
		r->d[i] = (uint32_t)s;
		carry = s >> 32;
	}
	if (carry) { r->d[n] = (uint32_t)carry; n++; }
	r->n = n;
}

/* r += v (single limb) */
void dfp_bn_add_u32(dfp_bn_t *r, uint32_t v)
{
	uint64_t carry = v;
	int i = 0;
	if (!v) return;
	while (carry && i < r->n) {
		uint64_t s = (uint64_t)r->d[i] + carry;
		r->d[i] = (uint32_t)s;
		carry = s >> 32;
		i++;
	}
	if (carry) { r->d[r->n] = (uint32_t)carry; r->n++; }
}

void dfp_bn_sub(dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b) /* requires a >= b */
{
	int i;
	uint64_t borrow = 0;
	for (i = 0; i < a->n; i++) {
		uint64_t av = a->d[i];
		uint64_t sub = borrow + (i < b->n ? (uint64_t)b->d[i] : 0);
		if (a->d[i] >= sub) { r->d[i] = (uint32_t)(av - sub); borrow = 0; }
		else { r->d[i] = (uint32_t)(av + 0x100000000ull - sub); borrow = 1; }
	}
	r->n = a->n;
	while (r->n > 0 && r->d[r->n - 1] == 0) r->n--;
}

void dfp_bn_mul(dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b)
{
	int i, j, n;
	if (a->n == 0 || b->n == 0) { r->n = 0; return; }
	n = a->n + b->n;
	for (i = 0; i < n; i++) r->d[i] = 0;
	for (i = 0; i < a->n; i++) {
		uint64_t carry = 0, av = a->d[i];
		if (!av) continue;
		for (j = 0; j < b->n; j++) {
			uint64_t s = (uint64_t)r->d[i + j] + av * b->d[j] + carry;
			r->d[i + j] = (uint32_t)s;
			carry = s >> 32;
		}
		/* propagate the final carry; it cannot loop (bounded by a->n adds) */
		j = i + b->n;
		while (carry) {
			uint64_t s = (uint64_t)r->d[j] + carry;
			r->d[j] = (uint32_t)s;
			carry = s >> 32;
			j++;
		}
	}
	r->n = n;
	while (r->n > 0 && r->d[r->n - 1] == 0) r->n--;
}

void dfp_bn_mul_u32(dfp_bn_t *r, const dfp_bn_t *a, uint32_t m)
{
	int i;
	uint64_t carry = 0;
	if (a->n == 0 || m == 0) { r->n = 0; return; }
	for (i = 0; i < a->n; i++) {
		uint64_t s = (uint64_t)a->d[i] * m + carry;
		r->d[i] = (uint32_t)s;
		carry = s >> 32;
	}
	if (carry) { r->d[a->n] = (uint32_t)carry; r->n = a->n + 1; }
	else r->n = a->n;
}

uint32_t dfp_bn_divrem_u32(dfp_bn_t *r, const dfp_bn_t *a, uint32_t m)
{
	int i;
	uint64_t rem = 0;
	for (i = a->n - 1; i >= 0; i--) {
		uint64_t cur = (rem << 32) | a->d[i];
		r->d[i] = (uint32_t)(cur / m);
		rem = cur % m;
	}
	r->n = a->n;
	while (r->n > 0 && r->d[r->n - 1] == 0) r->n--;
	return (uint32_t)rem;
}

void dfp_bn_shl(dfp_bn_t *r, const dfp_bn_t *a, int bits)
{
	int limbs = bits >> 5, sh = bits & 31, i;
	if (a->n == 0) { r->n = 0; return; }
	if (sh == 0) {
		for (i = a->n - 1; i >= 0; i--) r->d[i + limbs] = a->d[i];
		for (i = 0; i < limbs; i++) r->d[i] = 0;
		r->n = a->n + limbs;
	} else {
		dfp_bn_t t;
		const dfp_bn_t *src = a;
		uint32_t carry = 0;
		/* the carry chain flows upward, so the scan must be ascending;
		   copy first when shifting in place (r == a) with whole limbs */
		if (r == a && limbs > 0) { dfp_bn_copy(&t, a); src = &t; }
		for (i = 0; i < src->n; i++) {
			uint64_t v = ((uint64_t)src->d[i] << sh) | carry;
			r->d[i + limbs] = (uint32_t)v;
			carry = (uint32_t)(v >> 32);
		}
		for (i = 0; i < limbs; i++) r->d[i] = 0;
		r->d[src->n + limbs] = carry;
		r->n = src->n + limbs + (carry ? 1 : 0);
	}
}

void dfp_bn_shr(dfp_bn_t *r, const dfp_bn_t *a, int bits, int *sticky)
{
	int limbs = bits >> 5, sh = bits & 31, i;
	if (sticky) *sticky = 0;
	if (a->n == 0) { r->n = 0; return; }
	if (limbs >= a->n) {
		if (sticky)
			for (i = 0; i < a->n; i++)
				if (a->d[i]) { *sticky = 1; break; }
		r->n = 0;
		return;
	}
	if (sticky) {
		for (i = 0; i < limbs; i++)
			if (a->d[i]) { *sticky = 1; break; }
		if (sh && (a->d[limbs] & ((1u << sh) - 1))) *sticky = 1;
	}
	if (sh == 0) {
		for (i = limbs; i < a->n; i++) r->d[i - limbs] = a->d[i];
		r->n = a->n - limbs;
	} else {
		for (i = limbs; i < a->n; i++) {
			uint32_t lo = a->d[i] >> sh;
			uint32_t hi = (i + 1 < a->n) ? (a->d[i + 1] << (32 - sh)) : 0;
			r->d[i - limbs] = lo | hi;
		}
		r->n = a->n - limbs;
	}
	while (r->n > 0 && r->d[r->n - 1] == 0) r->n--;
}

int dfp_bn_bitlen(const dfp_bn_t *a)
{
	int i = 31;
	uint32_t v;
	if (a->n == 0) return 0;
	v = a->d[a->n - 1];
	while (i > 0 && !(v & (1u << i))) i--;
	return (a->n - 1) * 32 + i + 1;
}

int dfp_bn_digits(const dfp_bn_t *a)
{
	dfp_bn_t t;
	int cnt = 0;
	if (a->n == 0) return 0;
	dfp_bn_copy(&t, a);
	while (t.n) {
		uint32_t rem = dfp_bn_divrem_u32(&t, &t, 1000000000u);
		if (t.n == 0) {
			uint32_t v = rem;
			do { cnt++; v /= 10; } while (v);
		} else {
			cnt += 9;
		}
	}
	return cnt;
}

void dfp_bn_pow10(dfp_bn_t *r, int k)
{
	dfp_bn_set_u32(r, 1);
	dfp_bn_mul_pow10(r, r, k);
}

void dfp_bn_mul_pow10(dfp_bn_t *r, const dfp_bn_t *a, int k)
{
	if (a->n == 0 || k == 0) { if (r != a) dfp_bn_copy(r, a); return; }
	if (r != a) dfp_bn_copy(r, a);
	while (k >= 9) { dfp_bn_mul_u32(r, r, 1000000000u); k -= 9; }
	if (k > 0) {
		uint32_t m = 10, i;
		for (i = 1; i < (uint32_t)k; i++) m *= 10;
		dfp_bn_mul_u32(r, r, m);
	}
}

/* acc = acc * 2 + bit, in place (used by the bit-by-bit division) */
static void dfp_bn_shl1_bit(dfp_bn_t *acc, uint32_t bit)
{
	int i;
	uint32_t carry = bit;
	for (i = 0; i < acc->n; i++) {
		uint32_t nc = acc->d[i] >> 31;
		acc->d[i] = (acc->d[i] << 1) | carry;
		carry = nc;
	}
	if (carry) { acc->d[acc->n] = 1; acc->n++; }
	if (bit && acc->n == 0) { acc->d[0] = 1; acc->n = 1; }
}

void dfp_bn_divmod(dfp_bn_t *q, dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b)
{
	int i, bits, qn;
	dfp_bn_t acc, aa;
	const dfp_bn_t *src = a;
	if (q == a) { dfp_bn_copy(&aa, a); src = &aa; }  /* q is zeroed below */
	dfp_bn_zero(q);
	dfp_bn_zero(&acc);
	bits = dfp_bn_bitlen(src);
	qn = (bits + 31) >> 5;
	for (i = 0; i < qn; i++) q->d[i] = 0;
	for (i = bits - 1; i >= 0; i--) {
		uint32_t bit = (src->d[i >> 5] >> (i & 31)) & 1u;
		dfp_bn_shl1_bit(&acc, bit);
		if (dfp_bn_cmp(&acc, b) >= 0) {
			dfp_bn_sub(&acc, &acc, b);
			q->d[i >> 5] |= 1u << (i & 31);
		}
	}
	q->n = qn;
	while (q->n > 0 && q->d[q->n - 1] == 0) q->n--;
	dfp_bn_copy(r, &acc);
}

void dfp_bn_from_dec(dfp_bn_t *x, const char *s, int len)
{
	int i = 0;
	dfp_bn_zero(x);
	while (i < len) {
		int take = len - i, j;
		uint32_t group = 0, pw;
		if (take > 9) take = 9;
		for (j = 0; j < take; j++)
			group = group * 10u + (uint32_t)(s[i + j] - '0');
		pw = 10;
		for (j = 1; j < take; j++) pw *= 10;
		dfp_bn_mul_u32(x, x, pw);   /* x * 10^take */
		dfp_bn_add_u32(x, group);
		i += take;
	}
}

int dfp_bn_to_dec(char *buf, const dfp_bn_t *a)
{
	dfp_bn_t t;
	int cnt = 0, i, j;
	char tmp[DFP_BN_MAX * 10 + 16]; /* ~6210 digits max, plenty */
	if (a->n == 0) { buf[0] = '0'; buf[1] = 0; return 1; }
	dfp_bn_copy(&t, a);
	while (t.n) {
		uint32_t rem = dfp_bn_divrem_u32(&t, &t, 1000000000u);
		if (t.n == 0) {
			uint32_t v = rem;
			do { tmp[cnt++] = (char)('0' + v % 10); v /= 10; } while (v);
		} else {
			int k;
			for (k = 0; k < 9; k++) { tmp[cnt++] = (char)('0' + rem % 10); rem /= 10; }
		}
	}
	for (i = 0, j = cnt - 1; j >= 0; j--, i++) buf[i] = tmp[j];
	buf[cnt] = 0;
	return cnt;
}
