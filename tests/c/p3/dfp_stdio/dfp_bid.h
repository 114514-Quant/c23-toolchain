/* dfp_bid.h — IEEE 754-2008 binary-integer-decimal (BID) soft-float runtime.
 * PH3-DFP-BID-RT (ELEC-669, U3/D2 of ELEC-500 phase 3).
 *
 * Self-contained decimal floating-point support for _Decimal32/_Decimal64/
 * _Decimal128 as the compiler will eventually lower them.  The storage
 * layout is bit-exact with GCC x86_64 libgcc BID (libbid):
 *
 *   bid32  (32 bits):  sign = bit 31.  Finite: bits 62..61 of the remaining
 *     field (bits 30..0) == 11 marks the large-coefficient encoding, else
 *     the small one:
 *       small: exponent = bits 30..23 (8 bits, biased by 101),
 *              coefficient = bits 22..0  (23 bits, value < 2^23).
 *       large: coefficient = 2^23 + bits 20..0, exponent = bits 28..21.
 *     Special (bits 30..26 = 11110): infinity; (11111): NaN, sNaN iff bit 25.
 *   bid64/128 analogous with the field widths below.
 *
 *   width    p    bias  emin    emax   ebits  small-shift  large-shift
 *   bid32    7    101   -95     96      8         23            21
 *   bid64    16   398   -383    383*    10        53            51
 *   bid128   34   6176  -6143   6144    14        113           111
 *
 * (*emax stored-exponent bound is emax-(p-1) = 384-15 = 369, biased 767.)
 *
 * Non-canonical inputs (coefficient >= 10^p) are treated as zero carrying
 * the original sign and exponent, per IEEE 754-2008.  All outputs are
 * canonical.
 *
 * Rounding mode: thread-local decimal rounding mode, stored at TCB offset
 * 2056 (right after errno at 2048, inside the 4096-byte zero-filled TCB
 * area, mirroring libc/src/errno/errno.c).  NOT _Thread_local — same
 * reasoning as errno.c: the libc archive is built without TLS models, so
 * the fixed TCB offset is the only per-thread storage the runtime offers.
 *
 * Exception flags reuse <fenv.h> feraiseexcept/fetestexcept (the flag bits
 * are the IEEE ones; the binary environment merely stores them).
 *
 * This file is the public (test-visible) surface; dfp_core.h holds the
 * internal bignum + rounding machinery.
 */
#ifndef _C23_DFP_BID_H
#define _C23_DFP_BID_H

#include <stdint.h>

/* BID storage types (bit-exact with GCC's _Decimal32/64/128 encodings). */
typedef uint32_t __c23_bid32_t;
typedef uint64_t __c23_bid64_t;
typedef struct { uint64_t lo; uint64_t hi; } __c23_bid128_t;

/* Decimal rounding modes (IEEE 754-2008 §4.3.1). */
#define __C23_DEC_TONEAREST        0  /* roundTiesToEven */
#define __C23_DEC_DOWNWARD         1  /* roundTowardNegative */
#define __C23_DEC_UPWARD           2  /* roundTowardPositive */
#define __C23_DEC_TOWARDZERO       3  /* roundTowardZero */
#define __C23_DEC_TONEARESTFROMZERO 4 /* roundTiesToAway */

/* Thread-local decimal rounding mode (TCB offset 2056, see dfp_common.c). */
int __c23_fe_dec_getround(void);
int __c23_fe_dec_setround(int round);

/* ---- bid32 API ------------------------------------------------------- */
__c23_bid32_t __c23_bid32_add(__c23_bid32_t a, __c23_bid32_t b);
__c23_bid32_t __c23_bid32_sub(__c23_bid32_t a, __c23_bid32_t b);
__c23_bid32_t __c23_bid32_mul(__c23_bid32_t a, __c23_bid32_t b);
__c23_bid32_t __c23_bid32_div(__c23_bid32_t a, __c23_bid32_t b);
__c23_bid32_t __c23_bid32_fma(__c23_bid32_t a, __c23_bid32_t b, __c23_bid32_t c);
__c23_bid32_t __c23_bid32_neg(__c23_bid32_t a);
__c23_bid32_t __c23_bid32_abs(__c23_bid32_t a);
__c23_bid32_t __c23_bid32_copysign(__c23_bid32_t a, __c23_bid32_t b);

int __c23_bid32_cmp(__c23_bid32_t a, __c23_bid32_t b);        /* -1/0/1, 2 unordered */
int __c23_bid32_cmp_sig(__c23_bid32_t a, __c23_bid32_t b);    /* any NaN -> FE_INVALID */
int __c23_bid32_cmp_quiet(__c23_bid32_t a, __c23_bid32_t b);  /* sNaN -> FE_INVALID */

int __c23_bid32_is_nan(__c23_bid32_t a);
int __c23_bid32_is_snan(__c23_bid32_t a);
int __c23_bid32_is_inf(__c23_bid32_t a);
int __c23_bid32_is_zero(__c23_bid32_t a);
int __c23_bid32_is_neg(__c23_bid32_t a);
int __c23_bid32_is_finite(__c23_bid32_t a);
int __c23_bid32_is_canonical(__c23_bid32_t a);
__c23_bid32_t __c23_bid32_canonicalize(__c23_bid32_t a);

__c23_bid64_t __c23_bid32_to_bid64(__c23_bid32_t a);
__c23_bid32_t __c23_bid64_to_bid32(__c23_bid64_t a);
void __c23_bid32_to_bid128(__c23_bid128_t *out, __c23_bid32_t a);
__c23_bid32_t __c23_bid128_to_bid32(const __c23_bid128_t *a);
void __c23_bid64_to_bid128(__c23_bid128_t *out, __c23_bid64_t a);
__c23_bid64_t __c23_bid128_to_bid64(const __c23_bid128_t *a);

__c23_bid32_t __c23_bid32_from_i64(int64_t v);
__c23_bid32_t __c23_bid32_from_u64(uint64_t v);
int64_t       __c23_bid32_to_i64(__c23_bid32_t a);
uint64_t      __c23_bid32_to_u64(__c23_bid32_t a);

__c23_bid32_t __c23_bid32_from_f32(float f);
__c23_bid32_t __c23_bid32_from_f64(double f);
__c23_bid32_t __c23_bid32_from_f80(long double f);
float         __c23_bid32_to_f32(__c23_bid32_t a);
double        __c23_bid32_to_f64(__c23_bid32_t a);
long double   __c23_bid32_to_f80(__c23_bid32_t a);

__c23_bid32_t __c23_bid32_from_str(const char *s, char **endptr);

/* ---- bid64 API ------------------------------------------------------- */
__c23_bid64_t __c23_bid64_add(__c23_bid64_t a, __c23_bid64_t b);
__c23_bid64_t __c23_bid64_sub(__c23_bid64_t a, __c23_bid64_t b);
__c23_bid64_t __c23_bid64_mul(__c23_bid64_t a, __c23_bid64_t b);
__c23_bid64_t __c23_bid64_div(__c23_bid64_t a, __c23_bid64_t b);
__c23_bid64_t __c23_bid64_fma(__c23_bid64_t a, __c23_bid64_t b, __c23_bid64_t c);
__c23_bid64_t __c23_bid64_neg(__c23_bid64_t a);
__c23_bid64_t __c23_bid64_abs(__c23_bid64_t a);
__c23_bid64_t __c23_bid64_copysign(__c23_bid64_t a, __c23_bid64_t b);

int __c23_bid64_cmp(__c23_bid64_t a, __c23_bid64_t b);
int __c23_bid64_cmp_sig(__c23_bid64_t a, __c23_bid64_t b);
int __c23_bid64_cmp_quiet(__c23_bid64_t a, __c23_bid64_t b);

int __c23_bid64_is_nan(__c23_bid64_t a);
int __c23_bid64_is_snan(__c23_bid64_t a);
int __c23_bid64_is_inf(__c23_bid64_t a);
int __c23_bid64_is_zero(__c23_bid64_t a);
int __c23_bid64_is_neg(__c23_bid64_t a);
int __c23_bid64_is_finite(__c23_bid64_t a);
int __c23_bid64_is_canonical(__c23_bid64_t a);
__c23_bid64_t __c23_bid64_canonicalize(__c23_bid64_t a);

__c23_bid64_t __c23_bid64_from_str(const char *s, char **endptr);

__c23_bid64_t __c23_bid64_from_i64(int64_t v);
__c23_bid64_t __c23_bid64_from_u64(uint64_t v);
int64_t       __c23_bid64_to_i64(__c23_bid64_t a);
uint64_t      __c23_bid64_to_u64(__c23_bid64_t a);

__c23_bid64_t __c23_bid64_from_f32(float f);
__c23_bid64_t __c23_bid64_from_f64(double f);
__c23_bid64_t __c23_bid64_from_f80(long double f);
float         __c23_bid64_to_f32(__c23_bid64_t a);
double        __c23_bid64_to_f64(__c23_bid64_t a);
long double   __c23_bid64_to_f80(__c23_bid64_t a);

/* ---- bid128 API (out-pointer convention) ----------------------------- */
void __c23_bid128_add(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b);
void __c23_bid128_sub(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b);
void __c23_bid128_mul(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b);
void __c23_bid128_div(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b);
void __c23_bid128_fma(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b,
                      const __c23_bid128_t *c);
void __c23_bid128_neg(__c23_bid128_t *out, const __c23_bid128_t *a);
void __c23_bid128_abs(__c23_bid128_t *out, const __c23_bid128_t *a);
void __c23_bid128_copysign(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b);

int __c23_bid128_cmp(const __c23_bid128_t *a, const __c23_bid128_t *b);
int __c23_bid128_cmp_sig(const __c23_bid128_t *a, const __c23_bid128_t *b);
int __c23_bid128_cmp_quiet(const __c23_bid128_t *a, const __c23_bid128_t *b);

int __c23_bid128_is_nan(const __c23_bid128_t *a);
int __c23_bid128_is_snan(const __c23_bid128_t *a);
int __c23_bid128_is_inf(const __c23_bid128_t *a);
int __c23_bid128_is_zero(const __c23_bid128_t *a);
int __c23_bid128_is_neg(const __c23_bid128_t *a);
int __c23_bid128_is_finite(const __c23_bid128_t *a);
int __c23_bid128_is_canonical(const __c23_bid128_t *a);
void __c23_bid128_canonicalize(__c23_bid128_t *out, const __c23_bid128_t *a);

void __c23_bid128_from_i64(__c23_bid128_t *out, int64_t v);
void __c23_bid128_from_u64(__c23_bid128_t *out, uint64_t v);
long long __c23_bid128_to_i64(const __c23_bid128_t *a);
unsigned long long __c23_bid128_to_u64(const __c23_bid128_t *a);

void __c23_bid128_from_f32(__c23_bid128_t *out, float f);
void __c23_bid128_from_f64(__c23_bid128_t *out, double f);
void __c23_bid128_from_f80(__c23_bid128_t *out, long double f);
float       __c23_bid128_to_f32(const __c23_bid128_t *a);
double      __c23_bid128_to_f64(const __c23_bid128_t *a);
long double __c23_bid128_to_f80(const __c23_bid128_t *a);

void __c23_bid128_from_str(__c23_bid128_t *out, const char *s, char **endptr);

/* ---- decode / encode --------------------------------------------------
 * cls: 0 = zero, 1 = finite nonzero, 2 = inf, 3 = qNaN, 4 = sNaN.
 * digits: coefficient in decimal, no leading zeros ("0" for zero);
 * exp: unbiased exponent, value = sign * digits * 10^exp.
 * canonical: 1 iff the encoding is canonical (coefficient < 10^p). */
typedef struct {
	int sign;
	int cls;
	int canonical;
	char digits[36];
	int ndigits;
	long long exp;
} __c23_dfp_info_t;

void __c23_bid32_decode(__c23_dfp_info_t *info, __c23_bid32_t a);
void __c23_bid64_decode(__c23_dfp_info_t *info, __c23_bid64_t a);
void __c23_bid128_decode(__c23_dfp_info_t *info, const __c23_bid128_t *a);

__c23_bid32_t __c23_bid32_encode(int sign, int cls, const char *digits, long long exp);
__c23_bid64_t __c23_bid64_encode(int sign, int cls, const char *digits, long long exp);
void __c23_bid128_encode(__c23_bid128_t *out, int sign, int cls, const char *digits, long long exp);

/* ---- quantum (exponent) ops ------------------------------------------ */
long long __c23_bid32_quantum(__c23_bid32_t a);      /* quantum exponent e */
long long __c23_bid32_llquantexp(__c23_bid32_t a);
int __c23_bid32_samequantum(__c23_bid32_t a, __c23_bid32_t b);
__c23_bid32_t __c23_bid32_quantize(__c23_bid32_t a, __c23_bid32_t b);

long long __c23_bid64_quantum(__c23_bid64_t a);
long long __c23_bid64_llquantexp(__c23_bid64_t a);
int __c23_bid64_samequantum(__c23_bid64_t a, __c23_bid64_t b);
__c23_bid64_t __c23_bid64_quantize(__c23_bid64_t a, __c23_bid64_t b);

long long __c23_bid128_quantum(const __c23_bid128_t *a);
long long __c23_bid128_llquantexp(const __c23_bid128_t *a);
int __c23_bid128_samequantum(const __c23_bid128_t *a, const __c23_bid128_t *b);
void __c23_bid128_quantize(__c23_bid128_t *out, const __c23_bid128_t *a, const __c23_bid128_t *b);

#endif /* _C23_DFP_BID_H */
