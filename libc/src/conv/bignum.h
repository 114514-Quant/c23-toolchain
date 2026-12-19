/* Internal big-integer helpers for the numeric conversion module.
 *
 * Used by strtod.c (correctly-rounded decimal/hex -> binary conversion) and
 * strfrom.c (exact binary -> decimal formatting).  The numbers involved are
 * bounded by the input caps enforced by the callers (at most ~5000 decimal
 * digits and exponents clamped to a few thousand), so a fixed capacity of
 * BN_LIMBS 32-bit limbs (40960 bits) is always sufficient.
 *
 * All operations are in place / through explicit pointers; nothing calls the
 * rest of the libc (the string/stdio modules may not exist yet at link time).
 */
#ifndef _C23_CONV_BIGNUM_H
#define _C23_CONV_BIGNUM_H

#include <stddef.h>
#include <stdint.h>

#define BN_LIMBS 1280 /* 40960 bits; covers 5^16508 and all capped shifts */

typedef struct {
    int len;               /* number of limbs in use, len >= 1, normalized */
    uint32_t d[BN_LIMBS];  /* little-endian: d[0] is least significant */
} bn;

void bn_zero(bn *a);
void bn_copy(bn *dst, const bn *src);
int bn_is_zero(const bn *a);
int bn_is_one(const bn *a);
void bn_from_u64(bn *a, uint64_t v);
/* Value of a run of decimal digits (most significant first). */
void bn_from_dec(bn *a, const char *digits, size_t ndigits);
void bn_mul_small(bn *a, uint32_t m); /* a *= m */
void bn_add_small(bn *a, uint32_t v); /* a += v */
void bn_shift_left(bn *a, int bits);   /* a <<= bits (capacity guaranteed by callers) */
int bn_bitlen(const bn *a);            /* index of highest set bit + 1; 0 if zero */
int bn_cmp(const bn *a, const bn *b);
void bn_sub(bn *a, const bn *b); /* a -= b; requires a >= b */
/* q = n / d, r = n % d (d != 0).  n, q, r may alias only if q == r is NULL-free
 * distinct storage; use separate objects. */
void bn_divmod(const bn *n, const bn *d, bn *q, bn *r);
/* Divide a by a small divisor in place; returns the remainder. */
uint32_t bn_div_small(bn *a, uint32_t m);
/* Decimal digits of a (most significant first, NUL-terminated) into out,
 * which must have room for BN_LIMBS * 10 + 8 bytes. */
void bn_to_dec(const bn *a, char *out);

#endif /* !_C23_CONV_BIGNUM_H */
