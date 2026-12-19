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

/* Rounding and evaluation. */
#define FLT_ROUNDS 1
#define FLT_EVAL_METHOD 0

/* IEC 60559 (IEEE 754-2008) formats. */
#define FLT_IS_IEC_60559 1
#define DBL_IS_IEC_60559 1
#define LDBL_IS_IEC_60559 1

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

#endif /* _C23_FLOAT_H */
