/* <float.h> — C23 §7.7 / §5.2.5.3.3 characteristics of floating types.
   Target: x86_64, IEEE binary32/binary64 (SSE2) and x87 80-bit extended
   long double (docs/DESIGN.md §2). */
#ifndef _C23_FLOAT_H
#define _C23_FLOAT_H

#define FLT_RADIX 2

/* Precision: number of base-FLT_RADIX digits in the significand. */
#define FLT_MANT_DIG 24
#define DBL_MANT_DIG 53
#define LDBL_MANT_DIG 64

/* Number of decimal digits q guaranteeing round-trip through the type. */
#define FLT_DIG 6
#define DBL_DIG 15
#define LDBL_DIG 18

/* Number of decimal digits n guaranteeing round-trip decimal -> type -> decimal. */
#define FLT_DECIMAL_DIG 9
#define DBL_DECIMAL_DIG 17
#define LDBL_DECIMAL_DIG 21
#define DECIMAL_DIG LDBL_DECIMAL_DIG

/* Exponent ranges. */
#define FLT_MIN_EXP (-125)
#define DBL_MIN_EXP (-1021)
#define LDBL_MIN_EXP (-16381)
#define FLT_MIN_10_EXP (-37)
#define DBL_MIN_10_EXP (-307)
#define LDBL_MIN_10_EXP (-4931)
#define FLT_MAX_EXP 128
#define DBL_MAX_EXP 1024
#define LDBL_MAX_EXP 16384
#define FLT_MAX_10_EXP 38
#define DBL_MAX_10_EXP 308
#define LDBL_MAX_10_EXP 4932

/* Maximum finite value, (1 - b^-p) * b^emax. */
#define FLT_MAX 0x1.fffffep+127F
#define DBL_MAX 0x1.fffffffffffffp+1023
#define LDBL_MAX 0x1.fffffffffffffffep+16383L

/* Maximum normalized positive finite value (equals the maximum here). */
#define FLT_NORM_MAX 0x1.fffffep+127F
#define DBL_NORM_MAX 0x1.fffffffffffffp+1023
#define LDBL_NORM_MAX 0x1.fffffffffffffffep+16383L

/* Difference between 1 and the least value greater than 1, b^(1-p). */
#define FLT_EPSILON 0x1p-23F
#define DBL_EPSILON 0x1p-52
#define LDBL_EPSILON 0x1p-63L

/* Minimum normalized positive value, b^(emin-1). */
#define FLT_MIN 0x1p-126F
#define DBL_MIN 0x1p-1022
#define LDBL_MIN 0x1p-16382L

/* Minimum positive value (subnormal). */
#define FLT_TRUE_MIN 0x1p-149F
#define DBL_TRUE_MIN 0x1p-1074
#define LDBL_TRUE_MIN 0x1p-16445L

/* Rounding and evaluation.  FLT_ROUNDS reflects the current (dynamic) rounding direction of
   the SSE unit that evaluates float and double (MXCSR.RC; C23 5.2.4.2.2 and footnote: it
   tracks fesetround): 0 toward zero, 1 to nearest, 2 upward, 3 downward.  The value is read
   by a libc helper (libc/src/fenv/flt_rounds.c). */
int __c23_flt_rounds(void);
#define FLT_ROUNDS (__c23_flt_rounds())
#define FLT_EVAL_METHOD 0

/* IEC 60559 (IEEE 754-2008) formats. */
#define FLT_IS_IEC_60559 1
#define DBL_IS_IEC_60559 1
/* long double is the x87 80-bit extended format, treated as a non-IEC 60559 extension. */
#define LDBL_IS_IEC_60559 0

/* Subnormals (obsolescent in C23, kept for completeness). */
#define FLT_HAS_SUBNORM 1
#define DBL_HAS_SUBNORM 1
#define LDBL_HAS_SUBNORM 1

/* Infinity, quiet NaN and signaling NaN constants. */
#define INFINITY (__builtin_inff())
#define NAN (__builtin_nanf(""))
#define FLT_SNAN __builtin_nansf("")
#define DBL_SNAN __builtin_nans("")
#define LDBL_SNAN __builtin_nansl("")

/* ---- decimal floating types (C23 5.2.4.2.3; U3/D1, FIX-P2-MAN102) ------- *
 * BID encoding (IEEE 754-2008 decimal32/64/128).  Present when the compiler
 * supports _Decimal32/_Decimal64/_Decimal128 (it predefines __DEC32_MANT_DIG__).
 */
#ifdef __DEC32_MANT_DIG__
#define DEC_EVAL_METHOD __DEC_EVAL_METHOD__

#define DEC32_MANT_DIG  __DEC32_MANT_DIG__
#define DEC64_MANT_DIG  __DEC64_MANT_DIG__
#define DEC128_MANT_DIG __DEC128_MANT_DIG__

#define DEC32_MIN_EXP  __DEC32_MIN_EXP__
#define DEC64_MIN_EXP  __DEC64_MIN_EXP__
#define DEC128_MIN_EXP __DEC128_MIN_EXP__

#define DEC32_MAX_EXP  __DEC32_MAX_EXP__
#define DEC64_MAX_EXP  __DEC64_MAX_EXP__
#define DEC128_MAX_EXP __DEC128_MAX_EXP__

#define DEC32_MAX  __DEC32_MAX__
#define DEC64_MAX  __DEC64_MAX__
#define DEC128_MAX __DEC128_MAX__

#define DEC32_EPSILON  __DEC32_EPSILON__
#define DEC64_EPSILON  __DEC64_EPSILON__
#define DEC128_EPSILON __DEC128_EPSILON__

#define DEC32_MIN  __DEC32_MIN__
#define DEC64_MIN  __DEC64_MIN__
#define DEC128_MIN __DEC128_MIN__

#define DEC32_TRUE_MIN  __DEC32_SUBNORMAL_MIN__
#define DEC64_TRUE_MIN  __DEC64_SUBNORMAL_MIN__
#define DEC128_TRUE_MIN __DEC128_SUBNORMAL_MIN__

#define DEC_INFINITY (__builtin_infd32())
#define DEC_NAN      (__builtin_nand32(""))
#define DEC32_SNAN   __builtin_nansd32("")
#define DEC64_SNAN   __builtin_nansd64("")
#define DEC128_SNAN  __builtin_nansd128("")
#endif /* __DEC32_MANT_DIG__ */

#endif /* _C23_FLOAT_H */
