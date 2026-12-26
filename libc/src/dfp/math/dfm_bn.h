/* dfm_bn.h — thin dfm-local wrappers over the runtime bignum API.
 * Generated mechanically from ../dfp_core.h; do not edit by hand. */
#ifndef _C23_DFM_BN_H
#define _C23_DFM_BN_H

static inline void bn_zero(dfp_bn_t *x) { dfp_bn_zero(x); }
static inline void bn_set_u32(dfp_bn_t *x, uint32_t v) { dfp_bn_set_u32(x, v); }
static inline void bn_set_u64(dfp_bn_t *x, uint64_t v) { dfp_bn_set_u64(x, v); }
static inline void bn_copy(dfp_bn_t *r, const dfp_bn_t *a) { dfp_bn_copy(r, a); }
static inline uint64_t bn_get_u64(const dfp_bn_t *a) { return dfp_bn_get_u64(a); }
static inline int bn_is_zero(const dfp_bn_t *a) { return dfp_bn_is_zero(a); }
static inline int bn_cmp(const dfp_bn_t *a, const dfp_bn_t *b) { return dfp_bn_cmp(a, b); }
static inline void bn_add(dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b) { dfp_bn_add(r, a, b); }
static inline void bn_add_u32(dfp_bn_t *r, uint32_t v) { dfp_bn_add_u32(r, v); }
static inline void bn_sub(dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b) { dfp_bn_sub(r, a, b); }
static inline void bn_mul(dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b) { dfp_bn_mul(r, a, b); }
static inline void bn_mul_u32(dfp_bn_t *r, const dfp_bn_t *a, uint32_t m) { dfp_bn_mul_u32(r, a, m); }
static inline uint32_t bn_divrem_u32(dfp_bn_t *r, const dfp_bn_t *a, uint32_t m) { dfp_bn_divrem_u32(r, a, m); }
static inline void bn_shl(dfp_bn_t *r, const dfp_bn_t *a, int bits) { dfp_bn_shl(r, a, bits); }
static inline void bn_shr(dfp_bn_t *r, const dfp_bn_t *a, int bits, int *sticky) { dfp_bn_shr(r, a, bits, sticky); }
static inline int bn_bitlen(const dfp_bn_t *a) { dfp_bn_bitlen(a); }
static inline int bn_digits(const dfp_bn_t *a) { dfp_bn_digits(a); }
static inline void bn_pow10(dfp_bn_t *r, int k) { dfp_bn_pow10(r, k); }
static inline void bn_mul_pow10(dfp_bn_t *r, const dfp_bn_t *a, int k) { dfp_bn_mul_pow10(r, a, k); }
static inline void bn_divmod(dfp_bn_t *q, dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b) { dfp_bn_divmod(q, r, a, b); }

#endif
