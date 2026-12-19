/* Internal big-integer helpers for the numeric conversion module. */
#include "bignum.h"

void bn_zero(bn *a) {
    int i;
    a->len = 1;
    a->d[0] = 0;
    /* keep the whole array defined without a memset call */
    for (i = 1; i < BN_LIMBS; i++) a->d[i] = 0;
}

void bn_copy(bn *dst, const bn *src) {
    int i;
    dst->len = src->len;
    for (i = 0; i < src->len; i++) dst->d[i] = src->d[i];
}

int bn_is_zero(const bn *a) {
    return a->len == 1 && a->d[0] == 0;
}

int bn_is_one(const bn *a) {
    return a->len == 1 && a->d[0] == 1;
}

void bn_from_u64(bn *a, uint64_t v) {
    bn_zero(a);
    a->d[0] = (uint32_t)v;
    a->d[1] = (uint32_t)(v >> 32);
    a->len = a->d[1] ? 2 : 1;
}

void bn_from_dec(bn *a, const char *digits, size_t ndigits) {
    /* process 9 digits at a time: a = a * 10^9 + chunk */
    size_t i = 0;
    bn_zero(a);
    while (i < ndigits) {
        size_t take = ndigits - i;
        uint32_t chunk = 0, mul = 1;
        size_t j;
        if (take > 9) take = 9;
        for (j = 0; j < take; j++) {
            chunk = chunk * 10u + (uint32_t)(digits[i + j] - '0');
            mul *= 10u;
        }
        if (i > 0) bn_mul_small(a, mul);
        bn_add_small(a, chunk);
        i += take;
    }
}

void bn_mul_small(bn *a, uint32_t m) {
    uint64_t carry = 0;
    int i;
    for (i = 0; i < a->len; i++) {
        uint64_t t = (uint64_t)a->d[i] * m + carry;
        a->d[i] = (uint32_t)t;
        carry = t >> 32;
    }
    while (carry && a->len < BN_LIMBS) {
        a->d[a->len++] = (uint32_t)carry;
        carry >>= 32;
    }
}

void bn_add_small(bn *a, uint32_t v) {
    uint64_t carry = v;
    int i;
    for (i = 0; i < a->len && carry; i++) {
        uint64_t t = (uint64_t)a->d[i] + carry;
        a->d[i] = (uint32_t)t;
        carry = t >> 32;
    }
    while (carry && a->len < BN_LIMBS) {
        a->d[a->len++] = (uint32_t)carry;
        carry >>= 32;
    }
}

void bn_shift_left(bn *a, int bits) {
    int limbs = bits >> 5;
    int sh = bits & 31;
    int i;
    if (bits <= 0) return;
    if (sh) {
        uint32_t hi = 0;
        for (i = 0; i < a->len; i++) {
            uint32_t cur = a->d[i];
            a->d[i] = (cur << sh) | hi;
            hi = cur >> (32 - sh);
        }
        if (hi && a->len < BN_LIMBS) a->d[a->len++] = hi;
    }
    if (limbs) {
        for (i = a->len - 1; i >= 0; i--) {
            int dst = i + limbs;
            if (dst < BN_LIMBS) a->d[dst] = a->d[i];
        }
        for (i = 0; i < limbs && i < BN_LIMBS; i++) a->d[i] = 0;
        a->len += limbs;
        if (a->len > BN_LIMBS) a->len = BN_LIMBS;
    }
}

int bn_bitlen(const bn *a) {
    int i;
    if (bn_is_zero(a)) return 0;
    i = a->len - 1;
    while (i > 0 && a->d[i] == 0) i--;
    {
        uint32_t t = a->d[i];
        int b = 0;
        while (t) {
            t >>= 1;
            b++;
        }
        return i * 32 + b;
    }
}

int bn_cmp(const bn *a, const bn *b) {
    int la = bn_bitlen(a), lb = bn_bitlen(b);
    int i;
    if (la != lb) return la < lb ? -1 : 1;
    for (i = (la + 31) / 32 - 1; i >= 0; i--) {
        uint32_t x = (i < a->len) ? a->d[i] : 0;
        uint32_t y = (i < b->len) ? b->d[i] : 0;
        if (x != y) return x < y ? -1 : 1;
    }
    return 0;
}

void bn_sub(bn *a, const bn *b) {
    uint64_t borrow = 0;
    int i;
    for (i = 0; i < a->len; i++) {
        uint64_t t = (uint64_t)a->d[i] - (uint64_t)(i < b->len ? b->d[i] : 0) - borrow;
        a->d[i] = (uint32_t)t;
        borrow = (t >> 63) & 1; /* 1 if the subtraction wrapped */
    }
    while (a->len > 1 && a->d[a->len - 1] == 0) a->len--;
}

static int bn_getbit(const bn *a, int i) {
    return (a->d[i >> 5] >> (i & 31)) & 1;
}

static void bn_setbit(bn *a, int i) {
    int limb = i >> 5;
    a->d[limb] |= (uint32_t)1 << (i & 31);
    if (limb + 1 > a->len) a->len = limb + 1;
}

void bn_divmod(const bn *n, const bn *d, bn *q, bn *r) {
    int bl, i;
    bn_zero(q);
    bn_zero(r);
    if (bn_is_zero(d)) return; /* callers never do this */
    if (bn_is_one(d)) {
        bn_copy(q, n);
        return;
    }
    bl = bn_bitlen(n);
    for (i = bl - 1; i >= 0; i--) {
        uint32_t carry = bn_getbit(n, i);
        /* r = (r << 1) | bit */
        {
            int j;
            uint32_t hi = 0;
            for (j = 0; j < r->len; j++) {
                uint32_t cur = r->d[j];
                r->d[j] = (cur << 1) | hi;
                hi = cur >> 31;
            }
            if (hi && r->len < BN_LIMBS) r->d[r->len++] = hi;
            r->d[0] |= carry;
        }
        if (bn_cmp(r, d) >= 0) {
            bn_sub(r, d);
            bn_setbit(q, i);
        }
    }
}

uint32_t bn_div_small(bn *a, uint32_t m) {
    uint64_t rem = 0;
    int i;
    for (i = a->len - 1; i >= 0; i--) {
        uint64_t cur = (rem << 32) | a->d[i];
        a->d[i] = (uint32_t)(cur / m);
        rem = cur % m;
    }
    while (a->len > 1 && a->d[a->len - 1] == 0) a->len--;
    return (uint32_t)rem;
}

void bn_to_dec(const bn *a, char *out) {
    /* worst case: 40960 bits ≈ 12330 digits; 9 digits per remainder pass */
    char tmp[BN_LIMBS * 10 + 8];
    bn t;
    int tl = 0, o = 0, i;
    if (bn_is_zero(a)) {
        out[0] = '0';
        out[1] = 0;
        return;
    }
    bn_copy(&t, a);
    while (!bn_is_zero(&t)) {
        uint32_t r = bn_div_small(&t, 1000000000u);
        int k;
        for (k = 0; k < 9; k++) {
            tmp[tl++] = (char)('0' + (int)(r % 10));
            r /= 10;
        }
    }
    while (tl > 0 && tmp[tl - 1] == '0') tl--;
    for (i = tl - 1; i >= 0; i--) out[o++] = tmp[i];
    out[o] = 0;
}
