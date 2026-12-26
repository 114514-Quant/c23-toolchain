/* dfp_core.h — internal machinery for the BID runtime (not installed).
 *
 * A decimal value is carried as (sign, coefficient bignum, exponent) with
 * value = sign * coeff * 10^exp.  The bignum is a fixed-capacity little-
 * endian u32 array; DFP_BN_MAX limbs = 23040 bits is sized for the largest
 * intermediate the binary<->decimal conversions need (a bid128 coefficient
 * times 10^6176, ~20500 bits) with slack.  Arithmetic paths only ever touch
 * a handful of limbs; every op tracks the active length so the fixed size
 * costs nothing but stack.
 */
#ifndef _C23_DFP_CORE_H
#define _C23_DFP_CORE_H

#include "dfp_bid.h"

/* 1280 limbs = 40960 bits: the widest intermediates are 5^16445 (~38.2k
 * bits, from the bid128 <- binary80 conversion) and 10^6176 (~20.5k bits,
 * from the decimal<->binary exponent scaling). */
#define DFP_BN_MAX 1280

typedef struct { int n; uint32_t d[DFP_BN_MAX]; } dfp_bn_t;

void dfp_bn_zero(dfp_bn_t *x);
void dfp_bn_set_u32(dfp_bn_t *x, uint32_t v);
void dfp_bn_set_u64(dfp_bn_t *x, uint64_t v);
void dfp_bn_copy(dfp_bn_t *r, const dfp_bn_t *a);
uint64_t dfp_bn_get_u64(const dfp_bn_t *a);                 /* low 64 bits */
int  dfp_bn_is_zero(const dfp_bn_t *a);
int  dfp_bn_cmp(const dfp_bn_t *a, const dfp_bn_t *b);          /* -1/0/1 */
void dfp_bn_add(dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b); /* r may alias */
void dfp_bn_add_u32(dfp_bn_t *r, uint32_t v);                /* r += v */
void dfp_bn_sub(dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b); /* requires a >= b */
void dfp_bn_mul(dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b); /* r must not alias */
void dfp_bn_mul_u32(dfp_bn_t *r, const dfp_bn_t *a, uint32_t m);
uint32_t dfp_bn_divrem_u32(dfp_bn_t *r, const dfp_bn_t *a, uint32_t m);
void dfp_bn_shl(dfp_bn_t *r, const dfp_bn_t *a, int bits);
void dfp_bn_shr(dfp_bn_t *r, const dfp_bn_t *a, int bits, int *sticky); /* sticky: bits lost != 0 */
int  dfp_bn_bitlen(const dfp_bn_t *a);
int  dfp_bn_digits(const dfp_bn_t *a);                      /* decimal digit count (>=1) */
void dfp_bn_pow10(dfp_bn_t *r, int k);                      /* 10^k, k >= 0 */
void dfp_bn_mul_pow10(dfp_bn_t *r, const dfp_bn_t *a, int k);   /* r = a * 10^k */
void dfp_bn_divmod(dfp_bn_t *q, dfp_bn_t *r, const dfp_bn_t *a, const dfp_bn_t *b); /* b != 0 */
void dfp_bn_from_dec(dfp_bn_t *x, const char *s, int len);  /* len decimal digits */
int  dfp_bn_to_dec(char *buf, const dfp_bn_t *a);           /* returns digit count */

/* Width parameters. */
typedef struct {
	int p;        /* precision in digits */
	int ebits;    /* exponent field width */
	int bias;     /* exponent bias */
	int emax;     /* largest decimal exponent (value form) */
	int shift_s;  /* small-coefficient bit shift */
	int shift_l;  /* large-coefficient bit shift */
	uint64_t coeff_mask_s;  /* small coefficient field mask (bid32/64) */
	uint64_t large_hi_bit;  /* 2^shift_s */
	uint64_t special_mask;  /* bits marking inf/nan (top of exponent area) */
	uint64_t enc_mask_s;    /* marker for the large encoding */
} dfp_params_t;

extern const dfp_params_t dfp_p32, dfp_p64, dfp_p128;

/* Decode w into (sign, coeff bn, unbiased exp, cls, canonical).
 * cls: 0 zero, 1 finite, 2 inf, 3 qnan, 4 snan.  Non-canonical coefficients
 * decode as zero (cls 0) with the original exponent, canonical = 0. */
void dfp_decode32(const dfp_params_t *pm, uint32_t w, int *sign, dfp_bn_t *m,
                  long long *exp, int *cls, int *canonical);
void dfp_decode64(const dfp_params_t *pm, uint64_t w, int *sign, dfp_bn_t *m,
                  long long *exp, int *cls, int *canonical);
void dfp_decode128(const dfp_params_t *pm, uint64_t lo, uint64_t hi, int *sign, dfp_bn_t *m,
                   long long *exp, int *cls, int *canonical);

/* Pack (sign, coeff < 10^p, unbiased exp) into the encoding.  Coefficient
 * must already be canonical (< 10^p); exp is clamped into the storable
 * range. */
unsigned int dfp_pack32(const dfp_params_t *pm, int sign, const dfp_bn_t *m, long long exp);
uint64_t dfp_pack64(const dfp_params_t *pm, int sign, const dfp_bn_t *m, long long exp);
void dfp_pack128(const dfp_params_t *pm, int sign, const dfp_bn_t *m, long long exp,
                 uint64_t *lo, uint64_t *hi);

/* Round the exact value sign * C * 10^E (C > 0) to pm's precision.
 * sticky_in: some positive contribution below the last kept digit was
 * already lost by the caller.  Writes the rounded (sign, coeff, exp) with
 * cls 0 (zero) or 1 (finite); overflow produces cls 2 (inf) with the
 * coefficient unset.  Raises FE_INEXACT / FE_OVERFLOW / FE_UNDERFLOW. */
void dfp_round(const dfp_params_t *pm, int sign, const dfp_bn_t *C, long long E,
               const dfp_bn_t *tail_num, const dfp_bn_t *tail_den, int tail_dir,
               int *cls, dfp_bn_t *m, long long *exp, int *flags);

/* Derived exponent bounds. */
#define DFP_EMIN(pm)  (1 - (pm)->emax)                    /* emin */
#define DFP_ETINY(pm) (1 - (pm)->emax - ((pm)->p - 1))    /* == -bias */

/* NaN / inf encodings. */
uint32_t dfp_nan32(int sign, int snan, uint32_t payload);
uint64_t dfp_nan64(int sign, int snan, uint64_t payload);
void dfp_nan128(uint64_t *lo, uint64_t *hi, int sign, int snan,
                uint64_t payload_lo, uint64_t payload_hi);

/* Decimal rounding mode (TCB offset 2056). */
int dfp_roundmode(void);

#endif /* _C23_DFP_CORE_H */
