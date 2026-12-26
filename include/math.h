/* math.h — C23 mathematics (specification header).
 *
 * Target decisions (docs/DESIGN.md §2): IEEE binary32 (float), binary64 (double),
 * x87 80-bit extended (long double, size 16, stored as 10 significant bytes).
 * FLT_EVAL_METHOD is 0 (SSE2): float_t = float, double_t = double.
 * Uses only the compiler builtins listed in docs/DESIGN.md §3, so the header
 * compiles both with c23cc and with Lean's bundled clang 15 (-std=c2x).
 *
 * The classification and comparison macros are implemented with plain C23
 * (unions + static inline helpers + _Generic / sizeof dispatch); no FP builtins
 * beyond __builtin_huge_val* / __builtin_inf* / __builtin_nan* are used.
 */
#ifndef _C23_MATH_H
#define _C23_MATH_H

/* ---- float_t / double_t (7.12.3) ---------------------------------------- */
#if defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ == 1
typedef double float_t;
typedef double double_t;
#elif defined(__FLT_EVAL_METHOD__) && __FLT_EVAL_METHOD__ == 2
typedef long double float_t;
typedef long double double_t;
#else                                   /* FLT_EVAL_METHOD == 0 (SSE2) */
typedef float float_t;
typedef double double_t;
#endif

/* ---- macros (7.12/7.12.2) ---------------------------------------------- */
#define HUGE_VAL  (__builtin_huge_val())
#define HUGE_VALF (__builtin_huge_valf())
#define HUGE_VALL (__builtin_huge_vall())
#define INFINITY  (__builtin_inff())
#define NAN       (__builtin_nanf(""))

/* fpclassify return values (distinct, order matters: finite < FP_NAN). */
#define FP_ZERO      0
#define FP_SUBNORMAL 1
#define FP_NORMAL    2
#define FP_INFINITE  3
#define FP_NAN       4

/* ilogb / llogb special results (int is 32-bit, two's complement). */
#define FP_ILOGB0   (-2147483647 - 1)   /* INT_MIN  */
#define FP_ILOGBNAN (2147483647)        /* INT_MAX  */

/* Rounding directions for the fromfp / ufromfp family (7.12.9.8). */
#define FP_INT_UPWARD            0
#define FP_INT_DOWNWARD          1
#define FP_INT_TOWARDZERO        2
#define FP_INT_TONEAREST         3
#define FP_INT_TONEARESTFROMZERO 4

/* Error handling (7.12.2): this implementation uses both mechanisms. */
#define MATH_ERRNO     1
#define MATH_ERREXCEPT 2
#define math_errhandling (MATH_ERRNO | MATH_ERREXCEPT)

/* ---- classification helpers --------------------------------------------- *
 * Bit-level inspection through unions; never raises FP exceptions.
 * x87 80-bit long double in memory (little-endian): bytes 0..7 mantissa,
 * bytes 8..9 = [exponent 15 bits | sign 1 bit]; the 16-byte storage is padded.
 */
static inline int __c23_fpclassifyf(float __x) {
  union { float __f; unsigned int __u; } __b;
  __b.__f = __x;
  unsigned int __e = (__b.__u >> 23) & 0xFFu;
  if (__e == 0xFFu)
    return (__b.__u & 0x007FFFFFu) ? FP_NAN : FP_INFINITE;
  if (__e == 0u)
    return (__b.__u & 0x007FFFFFu) ? FP_SUBNORMAL : FP_ZERO;
  return FP_NORMAL;
}

static inline int __c23_fpclassifyd(double __x) {
  union { double __d; unsigned long long __u; } __b;
  __b.__d = __x;
  unsigned long long __e = (__b.__u >> 52) & 0x7FFu;
  if (__e == 0x7FFu)
    return (__b.__u & 0x000FFFFFFFFFFFFFull) ? FP_NAN : FP_INFINITE;
  if (__e == 0u)
    return (__b.__u & 0x000FFFFFFFFFFFFFull) ? FP_SUBNORMAL : FP_ZERO;
  return FP_NORMAL;
}

static inline int __c23_fpclassifyl(long double __x) {
  union { long double __l; unsigned short __w[8]; } __b;
  __b.__l = __x;
  unsigned int __e = (unsigned int)(__b.__w[4] & 0x7FFFu);
  unsigned long long __m = (unsigned long long)__b.__w[0]
                         | ((unsigned long long)__b.__w[1] << 16)
                         | ((unsigned long long)__b.__w[2] << 32)
                         | ((unsigned long long)__b.__w[3] << 48);
  if (__e == 0x7FFFu)
    return (__m & 0x7FFFFFFFFFFFFFFFull) ? FP_NAN : FP_INFINITE;
  if (__e == 0u)
    return __m ? FP_SUBNORMAL : FP_ZERO;
  return FP_NORMAL;
}

static inline int __c23_signbitf(float __x) {
  union { float __f; unsigned int __u; } __b;
  __b.__f = __x;
  return (int)(__b.__u >> 31);
}

static inline int __c23_signbitd(double __x) {
  union { double __d; unsigned long long __u; } __b;
  __b.__d = __x;
  return (int)(__b.__u >> 63);
}

static inline int __c23_signbitl(long double __x) {
  union { long double __l; unsigned short __w[8]; } __b;
  __b.__l = __x;
  return (int)(__b.__w[4] >> 15);
}

/* A signaling NaN has an all-ones exponent, a nonzero payload and a clear
   quiet bit (bit 22 of float / bit 51 of double / bit 62 of the x87 mantissa). */
static inline int __c23_issignalingf(float __x) {
  union { float __f; unsigned int __u; } __b;
  __b.__f = __x;
  return (__b.__u & 0x7FFFFFFFu) > 0x7F800000u && !(__b.__u & 0x00400000u);
}

static inline int __c23_issignalingd(double __x) {
  union { double __d; unsigned long long __u; } __b;
  __b.__d = __x;
  return (__b.__u & 0x7FFFFFFFFFFFFFFFull) > 0x7FF0000000000000ull
      && !(__b.__u & 0x0008000000000000ull);
}

static inline int __c23_issignalingl(long double __x) {
  union { long double __l; unsigned short __w[8]; } __b;
  __b.__l = __x;
  unsigned long long __m = (unsigned long long)__b.__w[0]
                         | ((unsigned long long)__b.__w[1] << 16)
                         | ((unsigned long long)__b.__w[2] << 32)
                         | ((unsigned long long)__b.__w[3] << 48);
  return (__b.__w[4] & 0x7FFFu) == 0x7FFFu
      && (__m & 0x7FFFFFFFFFFFFFFFull) != 0
      && !(__m & 0x4000000000000000ull);
}

/* Quiet unordered test: true iff at least one argument is a (quiet) NaN. */
static inline int __c23_isunorderedf(float __x, float __y) { return __x != __x || __y != __y; }
static inline int __c23_isunorderedd(double __x, double __y) { return __x != __x || __y != __y; }
static inline int __c23_isunorderedl(long double __x, long double __y) { return __x != __x || __y != __y; }

/* Equality that raises FE_INVALID for unordered (NaN) operands (7.12.17).
 * The volatile subtraction is performed at run time so the hardware raises
 * the invalid exception even when the arguments are compile-time constants. */
static inline int __c23_iseqsigf(float __x, float __y) {
  volatile float __vx = __x, __vy = __y;
  if (__vx != __vx || __vy != __vy) {
    /* unordered: raise FE_INVALID even for quiet NaNs (7.12.17.1); an ordered
       (signalling) comparison of a quiet NaN raises it, a subtraction does not. */
    volatile double __q = __builtin_nan(""); volatile int __r = __q < __q; (void)__r;
    return 0;
  }
  return __vx == __vy;
}
static inline int __c23_iseqsigd(double __x, double __y) {
  volatile double __vx = __x, __vy = __y;
  if (__vx != __vx || __vy != __vy) {
    /* unordered: raise FE_INVALID even for quiet NaNs (7.12.17.1); an ordered
       (signalling) comparison of a quiet NaN raises it, a subtraction does not. */
    volatile double __q = __builtin_nan(""); volatile int __r = __q < __q; (void)__r;
    return 0;
  }
  return __vx == __vy;
}
static inline int __c23_iseqsigl(long double __x, long double __y) {
  volatile long double __vx = __x, __vy = __y;
  if (__vx != __vx || __vy != __vy) {
    /* unordered: raise FE_INVALID even for quiet NaNs (7.12.17.1); an ordered
       (signalling) comparison of a quiet NaN raises it, a subtraction does not. */
    volatile double __q = __builtin_nan(""); volatile int __r = __q < __q; (void)__r;
    return 0;
  }
  return __vx == __vy;
}

/* ---- classification macros (7.12.3.1-7.12.3.6) -------------------------- *
 * Dispatch on the size of the (unevaluated) argument; integer arguments
 * fall into the float/double bucket by size and are converted, which matches
 * the standard's "as if converted to double" requirement.
 */
#define __c23_fpclassify_bin(x) \
  (sizeof(x) == sizeof(float) ? __c23_fpclassifyf((float)(x)) \
   : sizeof(x) == sizeof(double) ? __c23_fpclassifyd((double)(x)) \
   : __c23_fpclassifyl((long double)(x)))

#define __c23_signbit_bin(x) \
  (sizeof(x) == sizeof(float) ? __c23_signbitf((float)(x)) \
   : sizeof(x) == sizeof(double) ? __c23_signbitd((double)(x)) \
   : __c23_signbitl((long double)(x)))

#ifdef __DEC32_MANT_DIG__
/* Decimal floating arguments (U3/D3, FIX-P2-MAN102) dispatch by type first; the
 * __c23_*dN helpers are libc functions (PH3-DFP-MATH). */
#define fpclassify(x) _Generic((x), \
  _Decimal32: __c23_fpclassifyd32((_Decimal32)(x)), \
  _Decimal64: __c23_fpclassifyd64((_Decimal64)(x)), \
  _Decimal128: __c23_fpclassifyd128((_Decimal128)(x)), \
  default: __c23_fpclassify_bin(x))
#define signbit(x) _Generic((x), \
  _Decimal32: __c23_signbitd32((_Decimal32)(x)), \
  _Decimal64: __c23_signbitd64((_Decimal64)(x)), \
  _Decimal128: __c23_signbitd128((_Decimal128)(x)), \
  default: __c23_signbit_bin(x))
#define iscanonical(x) _Generic((x), \
  _Decimal32: __c23_iscanonicald32((_Decimal32)(x)), \
  _Decimal64: __c23_iscanonicald64((_Decimal64)(x)), \
  _Decimal128: __c23_iscanonicald128((_Decimal128)(x)), \
  default: ((void)(x), 1))   /* all binary formats are canonical */
#else
#define fpclassify(x) __c23_fpclassify_bin(x)
#define signbit(x) __c23_signbit_bin(x)
#define iscanonical(x)  ((void)(x), 1)   /* all our formats are canonical */
#endif
#define isfinite(x)      (fpclassify(x) < FP_INFINITE)
#define isinf(x)         (fpclassify(x) == FP_INFINITE)
#define isnan(x)         (fpclassify(x) == FP_NAN)
#define isnormal(x)      (fpclassify(x) == FP_NORMAL)
#define issubnormal(x)   (fpclassify(x) == FP_SUBNORMAL)
#define iszero(x)        (fpclassify(x) == FP_ZERO)

#define __c23_issignaling_bin(x) \
  (sizeof(x) == sizeof(float) ? __c23_issignalingf((float)(x)) \
   : sizeof(x) == sizeof(double) ? __c23_issignalingd((double)(x)) \
   : __c23_issignalingl((long double)(x)))
#ifdef __DEC32_MANT_DIG__
#define issignaling(x) _Generic((x), \
  _Decimal32: __c23_issignalingd32((_Decimal32)(x)), \
  _Decimal64: __c23_issignalingd64((_Decimal64)(x)), \
  _Decimal128: __c23_issignalingd128((_Decimal128)(x)), \
  default: __c23_issignaling_bin(x))
#else
#define issignaling(x) __c23_issignaling_bin(x)
#endif

/* ---- comparison macros (7.12.17) ---------------------------------------- *
 * Quiet comparisons: unlike the relational operators, which raise FE_INVALID for
 * any NaN operand (F.9.3, PH3-FLTFIX), these never raise it for quiet NaNs.
 * Binary types use the quiet __builtin_is* (lowered to ucomis*); decimal types
 * test for unordered operands quietly first (Annex F enable kit FIX-P2-MAN115).
 */
static inline int __c23_isgreaterf(float __x, float __y) { return __builtin_isgreater(__x, __y); }
static inline int __c23_isgreaterd(double __x, double __y) { return __builtin_isgreater(__x, __y); }
static inline int __c23_isgreaterl(long double __x, long double __y) { return __builtin_isgreater(__x, __y); }
static inline int __c23_isgreaterequalf(float __x, float __y) { return __builtin_isgreaterequal(__x, __y); }
static inline int __c23_isgreaterequald(double __x, double __y) { return __builtin_isgreaterequal(__x, __y); }
static inline int __c23_isgreaterequall(long double __x, long double __y) { return __builtin_isgreaterequal(__x, __y); }
static inline int __c23_islessf(float __x, float __y) { return __builtin_isless(__x, __y); }
static inline int __c23_islessd(double __x, double __y) { return __builtin_isless(__x, __y); }
static inline int __c23_islessl(long double __x, long double __y) { return __builtin_isless(__x, __y); }
static inline int __c23_islessequalf(float __x, float __y) { return __builtin_islessequal(__x, __y); }
static inline int __c23_islessequald(double __x, double __y) { return __builtin_islessequal(__x, __y); }
static inline int __c23_islessequall(long double __x, long double __y) { return __builtin_islessequal(__x, __y); }
static inline int __c23_islessgreaterf(float __x, float __y) { return __builtin_islessgreater(__x, __y); }
static inline int __c23_islessgreaterd(double __x, double __y) { return __builtin_islessgreater(__x, __y); }
static inline int __c23_islessgreaterl(long double __x, long double __y) { return __builtin_islessgreater(__x, __y); }

#ifdef __DEC32_MANT_DIG__
#define isgreater(x, y) \
  _Generic((x) + (y), \
           float: __c23_isgreaterf, double: __c23_isgreaterd, long double: __c23_isgreaterl, \
           _Decimal32: __c23_isgreaterd32, _Decimal64: __c23_isgreaterd64, \
           _Decimal128: __c23_isgreaterd128, \
           default: __c23_isgreaterd)((x), (y))
#define isgreaterequal(x, y) \
  _Generic((x) + (y), \
           float: __c23_isgreaterequalf, double: __c23_isgreaterequald, long double: __c23_isgreaterequall, \
           _Decimal32: __c23_isgreaterequald32, _Decimal64: __c23_isgreaterequald64, \
           _Decimal128: __c23_isgreaterequald128, \
           default: __c23_isgreaterequald)((x), (y))
#define isless(x, y) \
  _Generic((x) + (y), \
           float: __c23_islessf, double: __c23_islessd, long double: __c23_islessl, \
           _Decimal32: __c23_islessd32, _Decimal64: __c23_islessd64, \
           _Decimal128: __c23_islessd128, \
           default: __c23_islessd)((x), (y))
#define islessequal(x, y) \
  _Generic((x) + (y), \
           float: __c23_islessequalf, double: __c23_islessequald, long double: __c23_islessequall, \
           _Decimal32: __c23_islessequald32, _Decimal64: __c23_islessequald64, \
           _Decimal128: __c23_islessequald128, \
           default: __c23_islessequald)((x), (y))
#define islessgreater(x, y) \
  _Generic((x) + (y), \
           float: __c23_islessgreaterf, double: __c23_islessgreaterd, long double: __c23_islessgreaterl, \
           _Decimal32: __c23_islessgreaterd32, _Decimal64: __c23_islessgreaterd64, \
           _Decimal128: __c23_islessgreaterd128, \
           default: __c23_islessgreaterd)((x), (y))

#define isunordered(x, y) \
  _Generic((x) + (y), \
           float: __c23_isunorderedf, double: __c23_isunorderedd, \
           long double: __c23_isunorderedl, \
           _Decimal32: __c23_isunorderedd32, _Decimal64: __c23_isunorderedd64, \
           _Decimal128: __c23_isunorderedd128, default: __c23_isunorderedd)((x), (y))

#define iseqsig(x, y) \
  _Generic((x) + (y), \
           float: __c23_iseqsigf, double: __c23_iseqsigd, \
           long double: __c23_iseqsigl, \
           _Decimal32: __c23_iseqsigd32, _Decimal64: __c23_iseqsigd64, \
           _Decimal128: __c23_iseqsigd128, default: __c23_iseqsigd)((x), (y))
#else
#define isgreater(x, y) \
  _Generic((x) + (y), \
           float: __c23_isgreaterf, double: __c23_isgreaterd, long double: __c23_isgreaterl, \
           default: __c23_isgreaterd)((x), (y))
#define isgreaterequal(x, y) \
  _Generic((x) + (y), \
           float: __c23_isgreaterequalf, double: __c23_isgreaterequald, long double: __c23_isgreaterequall, \
           default: __c23_isgreaterequald)((x), (y))
#define isless(x, y) \
  _Generic((x) + (y), \
           float: __c23_islessf, double: __c23_islessd, long double: __c23_islessl, \
           default: __c23_islessd)((x), (y))
#define islessequal(x, y) \
  _Generic((x) + (y), \
           float: __c23_islessequalf, double: __c23_islessequald, long double: __c23_islessequall, \
           default: __c23_islessequald)((x), (y))
#define islessgreater(x, y) \
  _Generic((x) + (y), \
           float: __c23_islessgreaterf, double: __c23_islessgreaterd, long double: __c23_islessgreaterl, \
           default: __c23_islessgreaterd)((x), (y))

#define isunordered(x, y) \
  _Generic((x) + (y), \
           float: __c23_isunorderedf, double: __c23_isunorderedd, \
           long double: __c23_isunorderedl, default: __c23_isunorderedd)((x), (y))

#define iseqsig(x, y) \
  _Generic((x) + (y), \
           float: __c23_iseqsigf, double: __c23_iseqsigd, \
           long double: __c23_iseqsigl, default: __c23_iseqsigd)((x), (y))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ---- trigonometric (7.12.4) --------------------------------------------- */
double acos(double);  float acosf(float);  long double acosl(long double);
double asin(double);  float asinf(float);  long double asinl(long double);
double atan(double);  float atanf(float);  long double atanl(long double);
double atan2(double, double);  float atan2f(float, float);  long double atan2l(long double, long double);
double cos(double);   float cosf(float);   long double cosl(long double);
double sin(double);   float sinf(float);   long double sinl(long double);
double tan(double);   float tanf(float);   long double tanl(long double);

/* C23 pi-scaled trigonometric: f(x) computes f(pi * x). */
double acospi(double);  float acospif(float);  long double acospil(long double);
double asinpi(double);  float asinpif(float);  long double asinpil(long double);
double atanpi(double);  float atanpif(float);  long double atanpil(long double);
double atan2pi(double, double);  float atan2pif(float, float);  long double atan2pil(long double, long double);
double cospi(double);  float cospif(float);  long double cospil(long double);
double sinpi(double);  float sinpif(float);  long double sinpil(long double);
double tanpi(double);  float tanpif(float);  long double tanpil(long double);

/* ---- hyperbolic (7.12.5) ------------------------------------------------ */
double acosh(double);  float acoshf(float);  long double acoshl(long double);
double asinh(double);  float asinhf(float);  long double asinhl(long double);
double atanh(double);  float atanhf(float);  long double atanhl(long double);
double cosh(double);   float coshf(float);   long double coshl(long double);
double sinh(double);   float sinhf(float);   long double sinhl(long double);
double tanh(double);   float tanhf(float);   long double tanhl(long double);

/* ---- exponential and logarithmic (7.12.6) ------------------------------- */
double exp(double);    float expf(float);    long double expl(long double);
double exp10(double);  float exp10f(float);  long double exp10l(long double);       /* C23 */
double exp10m1(double); float exp10m1f(float); long double exp10m1l(long double);    /* C23 */
double exp2(double);   float exp2f(float);   long double exp2l(long double);
double exp2m1(double); float exp2m1f(float); long double exp2m1l(long double);      /* C23 */
double expm1(double);  float expm1f(float);  long double expm1l(long double);
double frexp(double, int *);  float frexpf(float, int *);  long double frexpl(long double, int *);
int ilogb(double);    int ilogbf(float);    int ilogbl(long double);
long llogb(double);   long llogbf(float);    long llogbl(long double);               /* C23 */
double ldexp(double, int);  float ldexpf(float, int);  long double ldexpl(long double, int);
double log(double);   float logf(float);   long double logl(long double);
double log10(double);  float log10f(float); long double log10l(long double);
double log10p1(double); float log10p1f(float); long double log10p1l(long double);    /* C23 */
double log1p(double);  float log1pf(float); long double log1pl(long double);
double log2(double);   float log2f(float);  long double log2l(long double);
double log2p1(double); float log2p1f(float); long double log2p1l(long double);      /* C23 */
double logb(double);   float logbf(float);  long double logbl(long double);
double logp1(double);  float logp1f(float); long double logp1l(long double);         /* C23 */
double modf(double, double *);  float modff(float, float *);  long double modfl(long double, long double *);
double scalbn(double, int);  float scalbnf(float, int);  long double scalbnl(long double, int);
double scalbln(double, long); float scalblnf(float, long); long double scalblnl(long double, long);

/* ---- power and absolute-value (7.12.7) ----------------------------------- */
double cbrt(double);   float cbrtf(float);   long double cbrtl(long double);
double compoundn(double, long long);  float compoundnf(float, long long);  long double compoundnl(long double, long long); /* C23 */
double fabs(double);   float fabsf(float);   long double fabsl(long double);
double hypot(double, double);  float hypotf(float, float);  long double hypotl(long double, long double);
double pow(double, double);  float powf(float, float);  long double powl(long double, long double);
double pown(double, long long);  float pownf(float, long long);  long double pownl(long double, long long); /* C23 */
double powr(double, double);  float powrf(float, float);  long double powrl(long double, long double);        /* C23 */
double rootn(double, long long);  float rootnf(float, long long);  long double rootnl(long double, long long); /* C23 */
double rsqrt(double);  float rsqrtf(float);  long double rsqrtl(long double);        /* C23 */
double sqrt(double);   float sqrtf(float);   long double sqrtl(long double);

/* ---- error and gamma (7.12.8) -------------------------------------------- */
double erf(double);   float erff(float);   long double erfl(long double);
double erfc(double);  float erfcf(float);  long double erfcl(long double);
double lgamma(double); float lgammaf(float); long double lgammal(long double);
double tgamma(double); float tgammaf(float); long double tgammal(long double);

/* ---- nearest integer (7.12.9) --------------------------------------------- */
double ceil(double);   float ceilf(float);   long double ceill(long double);
double floor(double);  float floorf(float);  long double floorl(long double);
double nearbyint(double); float nearbyintf(float); long double nearbyintl(long double);
double rint(double);   float rintf(float);   long double rintl(long double);
long lrint(double);    long lrintf(float);   long lrintl(long double);
long long llrint(double); long long llrintf(float); long long llrintl(long double);
double round(double);  float roundf(float);  long double roundl(long double);
long lround(double);   long lroundf(float);  long lroundl(long double);
long long llround(double); long long llroundf(float); long long llroundl(long double);
double roundeven(double); float roundevenf(float); long double roundevenl(long double); /* C23 */
double trunc(double);  float truncf(float);  long double truncl(long double);
/* C23 7.12.9.10-11: round to an integer of the given width; the result has the argument's floating type. */
double fromfp(double, int, unsigned int);  float fromfpf(float, int, unsigned int);  long double fromfpl(long double, int, unsigned int);
double ufromfp(double, int, unsigned int); float ufromfpf(float, int, unsigned int); long double ufromfpl(long double, int, unsigned int);
double fromfpx(double, int, unsigned int); float fromfpxf(float, int, unsigned int); long double fromfpxl(long double, int, unsigned int);
double ufromfpx(double, int, unsigned int); float ufromfpxf(float, int, unsigned int); long double ufromfpxl(long double, int, unsigned int);

/* ---- remainder (7.12.10) --------------------------------------------------- */
double fmod(double, double);  float fmodf(float, float);  long double fmodl(long double, long double);
double remainder(double, double); float remainderf(float, float); long double remainderl(long double, long double);
double remquo(double, double, int *); float remquof(float, float, int *); long double remquol(long double, long double, int *);

/* ---- manipulation (7.12.11) ------------------------------------------------- */
double copysign(double, double); float copysignf(float, float); long double copysignl(long double, long double);
double nan(const char *);  float nanf(const char *);  long double nanl(const char *);
double nextafter(double, double); float nextafterf(float, float); long double nextafterl(long double, long double);
double nexttoward(double, long double); float nexttowardf(float, long double); long double nexttowardl(long double, long double);
double nextup(double);   float nextupf(float);   long double nextupl(long double);    /* C23 */
double nextdown(double); float nextdownf(float); long double nextdownl(long double);  /* C23 */
/* C23 canonicalization and NaN payload (7.12.11.8-7.12.11.11). */
int canonicalize(double *, const double *); int canonicalizef(float *, const float *); int canonicalizel(long double *, const long double *);
int totalorder(const double *, const double *); int totalorderf(const float *, const float *); int totalorderl(const long double *, const long double *);
int totalordermag(const double *, const double *); int totalordermagf(const float *, const float *); int totalordermagl(const long double *, const long double *);
double getpayload(const double *); float getpayloadf(const float *); long double getpayloadl(const long double *);
int setpayload(double *, double); int setpayloadf(float *, float); int setpayloadl(long double *, long double);
int setpayloadsig(double *, double); int setpayloadsigf(float *, float); int setpayloadsigl(long double *, long double);

/* ---- maximum, minimum and positive difference (7.12.12) --------------------- */
double fdim(double, double); float fdimf(float, float); long double fdiml(long double, long double);
double fmax(double, double); float fmaxf(float, float); long double fmaxl(long double, long double);
double fmin(double, double); float fminf(float, float); long double fminl(long double, long double);
/* C23 NaN-propagating / numeric maximum and minimum. */
double fmaximum(double, double); float fmaximumf(float, float); long double fmaximuml(long double, long double);
double fminimum(double, double); float fminimumf(float, float); long double fminimuml(long double, long double);
double fmaximum_mag(double, double); float fmaximum_magf(float, float); long double fmaximum_magl(long double, long double);
double fminimum_mag(double, double); float fminimum_magf(float, float); long double fminimum_magl(long double, long double);
double fmaximum_num(double, double); float fmaximum_numf(float, float); long double fmaximum_numl(long double, long double);
double fminimum_num(double, double); float fminimum_numf(float, float); long double fminimum_numl(long double, long double);
double fmaximum_mag_num(double, double); float fmaximum_mag_numf(float, float); long double fmaximum_mag_numl(long double, long double);
double fminimum_mag_num(double, double); float fminimum_mag_numf(float, float); long double fminimum_mag_numl(long double, long double);

/* ---- fused multiply-add (7.12.13) -------------------------------------------- */
double fma(double, double, double); float fmaf(float, float, float); long double fmal(long double, long double, long double);

/* ---- narrowing operations (C23 7.12.14): the result is rounded once to the
 *      narrower return type.  f* : double -> float, f*l : long double -> float,
 *      d*l : long double -> double. ------------------------------------------ */
float fadd(double, double);        float faddl(long double, long double);        double daddl(long double, long double);
float fsub(double, double);        float fsubl(long double, long double);        double dsubl(long double, long double);
float fmul(double, double);        float fmull(long double, long double);        double dmull(long double, long double);
float fdiv(double, double);        float fdivl(long double, long double);        double ddivl(long double, long double);
float ffma(double, double, double); float ffmal(long double, long double, long double); double dfmal(long double, long double, long double);
float fsqrt(double);               float fsqrtl(long double);                    double dsqrtl(long double);

#ifdef __cplusplus
}
#endif

/* ---- decimal floating functions (C23 7.12, U3/D3, FIX-P2-MAN102) -------- *
 * Exact operations (classification helpers, rounding, remainder, min/max,
 * fma, sqrt, exponent/quantum manipulation, encodings, narrowing) belong to
 * PH3-DFP-MATH; the approximated functions (trigonometric, hyperbolic,
 * exponential, logarithmic, power, error and gamma) to PH3-DFP-TRANS. */
#ifdef __DEC32_MANT_DIG__
#define HUGE_VAL_D32  (__builtin_infd32())
#define HUGE_VAL_D64  (__builtin_infd64())
#define HUGE_VAL_D128 (__builtin_infd128())
#define DEC_INFINITY  (__builtin_infd32())
#define DEC_NAN       (__builtin_nand32(""))
#if __DEC_EVAL_METHOD__ == 0
typedef _Decimal32 _Decimal32_t;
typedef _Decimal64 _Decimal64_t;
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* _Decimal32 */
int __c23_fpclassifyd32(_Decimal32);  int __c23_signbitd32(_Decimal32);  int __c23_issignalingd32(_Decimal32);  int __c23_iscanonicald32(_Decimal32);
int __c23_isunorderedd32(_Decimal32, _Decimal32);  int __c23_iseqsigd32(_Decimal32, _Decimal32);
_Decimal32 fabsd32(_Decimal32); _Decimal32 ceild32(_Decimal32); _Decimal32 floord32(_Decimal32); _Decimal32 nearbyintd32(_Decimal32);
_Decimal32 rintd32(_Decimal32); _Decimal32 roundd32(_Decimal32); _Decimal32 roundevend32(_Decimal32); _Decimal32 truncd32(_Decimal32);
_Decimal32 nextupd32(_Decimal32); _Decimal32 nextdownd32(_Decimal32); _Decimal32 quantumd32(_Decimal32); _Decimal32 sqrtd32(_Decimal32);
_Decimal32 logbd32(_Decimal32);
_Decimal32 acosd32(_Decimal32); _Decimal32 asind32(_Decimal32); _Decimal32 atand32(_Decimal32); _Decimal32 cosd32(_Decimal32);
_Decimal32 sind32(_Decimal32); _Decimal32 tand32(_Decimal32); _Decimal32 acospid32(_Decimal32); _Decimal32 asinpid32(_Decimal32);
_Decimal32 atanpid32(_Decimal32); _Decimal32 cospid32(_Decimal32); _Decimal32 sinpid32(_Decimal32); _Decimal32 tanpid32(_Decimal32);
_Decimal32 acoshd32(_Decimal32); _Decimal32 asinhd32(_Decimal32); _Decimal32 atanhd32(_Decimal32); _Decimal32 coshd32(_Decimal32);
_Decimal32 sinhd32(_Decimal32); _Decimal32 tanhd32(_Decimal32); _Decimal32 expd32(_Decimal32); _Decimal32 exp10d32(_Decimal32);
_Decimal32 exp10m1d32(_Decimal32); _Decimal32 exp2d32(_Decimal32); _Decimal32 exp2m1d32(_Decimal32); _Decimal32 expm1d32(_Decimal32);
_Decimal32 logd32(_Decimal32); _Decimal32 log10d32(_Decimal32); _Decimal32 log10p1d32(_Decimal32); _Decimal32 log1pd32(_Decimal32);
_Decimal32 logp1d32(_Decimal32); _Decimal32 log2d32(_Decimal32); _Decimal32 log2p1d32(_Decimal32); _Decimal32 cbrtd32(_Decimal32);
_Decimal32 rsqrtd32(_Decimal32); _Decimal32 erfd32(_Decimal32); _Decimal32 erfcd32(_Decimal32); _Decimal32 lgammad32(_Decimal32);
_Decimal32 tgammad32(_Decimal32);
_Decimal32 fmodd32(_Decimal32, _Decimal32); _Decimal32 remainderd32(_Decimal32, _Decimal32); _Decimal32 copysignd32(_Decimal32, _Decimal32);
_Decimal32 nextafterd32(_Decimal32, _Decimal32); _Decimal32 fdimd32(_Decimal32, _Decimal32); _Decimal32 fmaxd32(_Decimal32, _Decimal32);
_Decimal32 fmind32(_Decimal32, _Decimal32); _Decimal32 fmaximumd32(_Decimal32, _Decimal32); _Decimal32 fminimumd32(_Decimal32, _Decimal32);
_Decimal32 fmaximum_magd32(_Decimal32, _Decimal32); _Decimal32 fminimum_magd32(_Decimal32, _Decimal32); _Decimal32 fmaximum_numd32(_Decimal32, _Decimal32);
_Decimal32 fminimum_numd32(_Decimal32, _Decimal32); _Decimal32 fmaximum_mag_numd32(_Decimal32, _Decimal32); _Decimal32 fminimum_mag_numd32(_Decimal32, _Decimal32);
_Decimal32 quantized32(_Decimal32, _Decimal32);
_Decimal32 atan2d32(_Decimal32, _Decimal32); _Decimal32 atan2pid32(_Decimal32, _Decimal32); _Decimal32 hypotd32(_Decimal32, _Decimal32);
_Decimal32 powd32(_Decimal32, _Decimal32); _Decimal32 powrd32(_Decimal32, _Decimal32);
_Decimal32 fmad32(_Decimal32, _Decimal32, _Decimal32);
_Decimal32 frexpd32(_Decimal32, int *);  _Decimal32 ldexpd32(_Decimal32, int);  int ilogbd32(_Decimal32);  long llogbd32(_Decimal32);
_Decimal32 modfd32(_Decimal32, _Decimal32 *);  _Decimal32 scalbnd32(_Decimal32, int);  _Decimal32 scalblnd32(_Decimal32, long);
_Decimal32 compoundnd32(_Decimal32, long long);  _Decimal32 pownd32(_Decimal32, long long);  _Decimal32 rootnd32(_Decimal32, long long);
long lrintd32(_Decimal32);  long long llrintd32(_Decimal32);  long lroundd32(_Decimal32);  long long llroundd32(_Decimal32);
_Decimal32 fromfpd32(_Decimal32, int, unsigned int);  _Decimal32 ufromfpd32(_Decimal32, int, unsigned int);
_Decimal32 fromfpxd32(_Decimal32, int, unsigned int);  _Decimal32 ufromfpxd32(_Decimal32, int, unsigned int);
_Decimal32 nand32(const char *);  _Decimal32 nexttowardd32(_Decimal32, _Decimal128);
int canonicalized32(_Decimal32 *, const _Decimal32 *);
int totalorderd32(const _Decimal32 *, const _Decimal32 *);  int totalordermagd32(const _Decimal32 *, const _Decimal32 *);
_Decimal32 getpayloadd32(const _Decimal32 *);  int setpayloadd32(_Decimal32 *, _Decimal32);  int setpayloadsigd32(_Decimal32 *, _Decimal32);
_Bool samequantumd32(_Decimal32, _Decimal32);  long long llquantexpd32(_Decimal32);
void encodedecd32(unsigned char [restrict static 4], const _Decimal32 *restrict);
void decodedecd32(_Decimal32 *restrict, const unsigned char [restrict static 4]);
void encodebind32(unsigned char [restrict static 4], const _Decimal32 *restrict);
void decodebind32(_Decimal32 *restrict, const unsigned char [restrict static 4]);

/* _Decimal64 */
int __c23_fpclassifyd64(_Decimal64);  int __c23_signbitd64(_Decimal64);  int __c23_issignalingd64(_Decimal64);  int __c23_iscanonicald64(_Decimal64);
int __c23_isunorderedd64(_Decimal64, _Decimal64);  int __c23_iseqsigd64(_Decimal64, _Decimal64);
_Decimal64 fabsd64(_Decimal64); _Decimal64 ceild64(_Decimal64); _Decimal64 floord64(_Decimal64); _Decimal64 nearbyintd64(_Decimal64);
_Decimal64 rintd64(_Decimal64); _Decimal64 roundd64(_Decimal64); _Decimal64 roundevend64(_Decimal64); _Decimal64 truncd64(_Decimal64);
_Decimal64 nextupd64(_Decimal64); _Decimal64 nextdownd64(_Decimal64); _Decimal64 quantumd64(_Decimal64); _Decimal64 sqrtd64(_Decimal64);
_Decimal64 logbd64(_Decimal64);
_Decimal64 acosd64(_Decimal64); _Decimal64 asind64(_Decimal64); _Decimal64 atand64(_Decimal64); _Decimal64 cosd64(_Decimal64);
_Decimal64 sind64(_Decimal64); _Decimal64 tand64(_Decimal64); _Decimal64 acospid64(_Decimal64); _Decimal64 asinpid64(_Decimal64);
_Decimal64 atanpid64(_Decimal64); _Decimal64 cospid64(_Decimal64); _Decimal64 sinpid64(_Decimal64); _Decimal64 tanpid64(_Decimal64);
_Decimal64 acoshd64(_Decimal64); _Decimal64 asinhd64(_Decimal64); _Decimal64 atanhd64(_Decimal64); _Decimal64 coshd64(_Decimal64);
_Decimal64 sinhd64(_Decimal64); _Decimal64 tanhd64(_Decimal64); _Decimal64 expd64(_Decimal64); _Decimal64 exp10d64(_Decimal64);
_Decimal64 exp10m1d64(_Decimal64); _Decimal64 exp2d64(_Decimal64); _Decimal64 exp2m1d64(_Decimal64); _Decimal64 expm1d64(_Decimal64);
_Decimal64 logd64(_Decimal64); _Decimal64 log10d64(_Decimal64); _Decimal64 log10p1d64(_Decimal64); _Decimal64 log1pd64(_Decimal64);
_Decimal64 logp1d64(_Decimal64); _Decimal64 log2d64(_Decimal64); _Decimal64 log2p1d64(_Decimal64); _Decimal64 cbrtd64(_Decimal64);
_Decimal64 rsqrtd64(_Decimal64); _Decimal64 erfd64(_Decimal64); _Decimal64 erfcd64(_Decimal64); _Decimal64 lgammad64(_Decimal64);
_Decimal64 tgammad64(_Decimal64);
_Decimal64 fmodd64(_Decimal64, _Decimal64); _Decimal64 remainderd64(_Decimal64, _Decimal64); _Decimal64 copysignd64(_Decimal64, _Decimal64);
_Decimal64 nextafterd64(_Decimal64, _Decimal64); _Decimal64 fdimd64(_Decimal64, _Decimal64); _Decimal64 fmaxd64(_Decimal64, _Decimal64);
_Decimal64 fmind64(_Decimal64, _Decimal64); _Decimal64 fmaximumd64(_Decimal64, _Decimal64); _Decimal64 fminimumd64(_Decimal64, _Decimal64);
_Decimal64 fmaximum_magd64(_Decimal64, _Decimal64); _Decimal64 fminimum_magd64(_Decimal64, _Decimal64); _Decimal64 fmaximum_numd64(_Decimal64, _Decimal64);
_Decimal64 fminimum_numd64(_Decimal64, _Decimal64); _Decimal64 fmaximum_mag_numd64(_Decimal64, _Decimal64); _Decimal64 fminimum_mag_numd64(_Decimal64, _Decimal64);
_Decimal64 quantized64(_Decimal64, _Decimal64);
_Decimal64 atan2d64(_Decimal64, _Decimal64); _Decimal64 atan2pid64(_Decimal64, _Decimal64); _Decimal64 hypotd64(_Decimal64, _Decimal64);
_Decimal64 powd64(_Decimal64, _Decimal64); _Decimal64 powrd64(_Decimal64, _Decimal64);
_Decimal64 fmad64(_Decimal64, _Decimal64, _Decimal64);
_Decimal64 frexpd64(_Decimal64, int *);  _Decimal64 ldexpd64(_Decimal64, int);  int ilogbd64(_Decimal64);  long llogbd64(_Decimal64);
_Decimal64 modfd64(_Decimal64, _Decimal64 *);  _Decimal64 scalbnd64(_Decimal64, int);  _Decimal64 scalblnd64(_Decimal64, long);
_Decimal64 compoundnd64(_Decimal64, long long);  _Decimal64 pownd64(_Decimal64, long long);  _Decimal64 rootnd64(_Decimal64, long long);
long lrintd64(_Decimal64);  long long llrintd64(_Decimal64);  long lroundd64(_Decimal64);  long long llroundd64(_Decimal64);
_Decimal64 fromfpd64(_Decimal64, int, unsigned int);  _Decimal64 ufromfpd64(_Decimal64, int, unsigned int);
_Decimal64 fromfpxd64(_Decimal64, int, unsigned int);  _Decimal64 ufromfpxd64(_Decimal64, int, unsigned int);
_Decimal64 nand64(const char *);  _Decimal64 nexttowardd64(_Decimal64, _Decimal128);
int canonicalized64(_Decimal64 *, const _Decimal64 *);
int totalorderd64(const _Decimal64 *, const _Decimal64 *);  int totalordermagd64(const _Decimal64 *, const _Decimal64 *);
_Decimal64 getpayloadd64(const _Decimal64 *);  int setpayloadd64(_Decimal64 *, _Decimal64);  int setpayloadsigd64(_Decimal64 *, _Decimal64);
_Bool samequantumd64(_Decimal64, _Decimal64);  long long llquantexpd64(_Decimal64);
void encodedecd64(unsigned char [restrict static 8], const _Decimal64 *restrict);
void decodedecd64(_Decimal64 *restrict, const unsigned char [restrict static 8]);
void encodebind64(unsigned char [restrict static 8], const _Decimal64 *restrict);
void decodebind64(_Decimal64 *restrict, const unsigned char [restrict static 8]);

/* _Decimal128 */
int __c23_fpclassifyd128(_Decimal128);  int __c23_signbitd128(_Decimal128);  int __c23_issignalingd128(_Decimal128);  int __c23_iscanonicald128(_Decimal128);
int __c23_isunorderedd128(_Decimal128, _Decimal128);  int __c23_iseqsigd128(_Decimal128, _Decimal128);
_Decimal128 fabsd128(_Decimal128); _Decimal128 ceild128(_Decimal128); _Decimal128 floord128(_Decimal128); _Decimal128 nearbyintd128(_Decimal128);
_Decimal128 rintd128(_Decimal128); _Decimal128 roundd128(_Decimal128); _Decimal128 roundevend128(_Decimal128); _Decimal128 truncd128(_Decimal128);
_Decimal128 nextupd128(_Decimal128); _Decimal128 nextdownd128(_Decimal128); _Decimal128 quantumd128(_Decimal128); _Decimal128 sqrtd128(_Decimal128);
_Decimal128 logbd128(_Decimal128);
_Decimal128 acosd128(_Decimal128); _Decimal128 asind128(_Decimal128); _Decimal128 atand128(_Decimal128); _Decimal128 cosd128(_Decimal128);
_Decimal128 sind128(_Decimal128); _Decimal128 tand128(_Decimal128); _Decimal128 acospid128(_Decimal128); _Decimal128 asinpid128(_Decimal128);
_Decimal128 atanpid128(_Decimal128); _Decimal128 cospid128(_Decimal128); _Decimal128 sinpid128(_Decimal128); _Decimal128 tanpid128(_Decimal128);
_Decimal128 acoshd128(_Decimal128); _Decimal128 asinhd128(_Decimal128); _Decimal128 atanhd128(_Decimal128); _Decimal128 coshd128(_Decimal128);
_Decimal128 sinhd128(_Decimal128); _Decimal128 tanhd128(_Decimal128); _Decimal128 expd128(_Decimal128); _Decimal128 exp10d128(_Decimal128);
_Decimal128 exp10m1d128(_Decimal128); _Decimal128 exp2d128(_Decimal128); _Decimal128 exp2m1d128(_Decimal128); _Decimal128 expm1d128(_Decimal128);
_Decimal128 logd128(_Decimal128); _Decimal128 log10d128(_Decimal128); _Decimal128 log10p1d128(_Decimal128); _Decimal128 log1pd128(_Decimal128);
_Decimal128 logp1d128(_Decimal128); _Decimal128 log2d128(_Decimal128); _Decimal128 log2p1d128(_Decimal128); _Decimal128 cbrtd128(_Decimal128);
_Decimal128 rsqrtd128(_Decimal128); _Decimal128 erfd128(_Decimal128); _Decimal128 erfcd128(_Decimal128); _Decimal128 lgammad128(_Decimal128);
_Decimal128 tgammad128(_Decimal128);
_Decimal128 fmodd128(_Decimal128, _Decimal128); _Decimal128 remainderd128(_Decimal128, _Decimal128); _Decimal128 copysignd128(_Decimal128, _Decimal128);
_Decimal128 nextafterd128(_Decimal128, _Decimal128); _Decimal128 fdimd128(_Decimal128, _Decimal128); _Decimal128 fmaxd128(_Decimal128, _Decimal128);
_Decimal128 fmind128(_Decimal128, _Decimal128); _Decimal128 fmaximumd128(_Decimal128, _Decimal128); _Decimal128 fminimumd128(_Decimal128, _Decimal128);
_Decimal128 fmaximum_magd128(_Decimal128, _Decimal128); _Decimal128 fminimum_magd128(_Decimal128, _Decimal128); _Decimal128 fmaximum_numd128(_Decimal128, _Decimal128);
_Decimal128 fminimum_numd128(_Decimal128, _Decimal128); _Decimal128 fmaximum_mag_numd128(_Decimal128, _Decimal128); _Decimal128 fminimum_mag_numd128(_Decimal128, _Decimal128);
_Decimal128 quantized128(_Decimal128, _Decimal128);
_Decimal128 atan2d128(_Decimal128, _Decimal128); _Decimal128 atan2pid128(_Decimal128, _Decimal128); _Decimal128 hypotd128(_Decimal128, _Decimal128);
_Decimal128 powd128(_Decimal128, _Decimal128); _Decimal128 powrd128(_Decimal128, _Decimal128);
_Decimal128 fmad128(_Decimal128, _Decimal128, _Decimal128);
_Decimal128 frexpd128(_Decimal128, int *);  _Decimal128 ldexpd128(_Decimal128, int);  int ilogbd128(_Decimal128);  long llogbd128(_Decimal128);
_Decimal128 modfd128(_Decimal128, _Decimal128 *);  _Decimal128 scalbnd128(_Decimal128, int);  _Decimal128 scalblnd128(_Decimal128, long);
_Decimal128 compoundnd128(_Decimal128, long long);  _Decimal128 pownd128(_Decimal128, long long);  _Decimal128 rootnd128(_Decimal128, long long);
long lrintd128(_Decimal128);  long long llrintd128(_Decimal128);  long lroundd128(_Decimal128);  long long llroundd128(_Decimal128);
_Decimal128 fromfpd128(_Decimal128, int, unsigned int);  _Decimal128 ufromfpd128(_Decimal128, int, unsigned int);
_Decimal128 fromfpxd128(_Decimal128, int, unsigned int);  _Decimal128 ufromfpxd128(_Decimal128, int, unsigned int);
_Decimal128 nand128(const char *);  _Decimal128 nexttowardd128(_Decimal128, _Decimal128);
int canonicalized128(_Decimal128 *, const _Decimal128 *);
int totalorderd128(const _Decimal128 *, const _Decimal128 *);  int totalordermagd128(const _Decimal128 *, const _Decimal128 *);
_Decimal128 getpayloadd128(const _Decimal128 *);  int setpayloadd128(_Decimal128 *, _Decimal128);  int setpayloadsigd128(_Decimal128 *, _Decimal128);
_Bool samequantumd128(_Decimal128, _Decimal128);  long long llquantexpd128(_Decimal128);
void encodedecd128(unsigned char [restrict static 16], const _Decimal128 *restrict);
void decodedecd128(_Decimal128 *restrict, const unsigned char [restrict static 16]);
void encodebind128(unsigned char [restrict static 16], const _Decimal128 *restrict);
void decodebind128(_Decimal128 *restrict, const unsigned char [restrict static 16]);

/* narrowing operations (7.12.14) */
_Decimal32 d32addd64(_Decimal64, _Decimal64);  _Decimal32 d32subd64(_Decimal64, _Decimal64);  _Decimal32 d32muld64(_Decimal64, _Decimal64);  _Decimal32 d32divd64(_Decimal64, _Decimal64);
_Decimal32 d32fmad64(_Decimal64, _Decimal64, _Decimal64);  _Decimal32 d32sqrtd64(_Decimal64);
_Decimal32 d32addd128(_Decimal128, _Decimal128);  _Decimal32 d32subd128(_Decimal128, _Decimal128);  _Decimal32 d32muld128(_Decimal128, _Decimal128);  _Decimal32 d32divd128(_Decimal128, _Decimal128);
_Decimal32 d32fmad128(_Decimal128, _Decimal128, _Decimal128);  _Decimal32 d32sqrtd128(_Decimal128);
_Decimal64 d64addd128(_Decimal128, _Decimal128);  _Decimal64 d64subd128(_Decimal128, _Decimal128);  _Decimal64 d64muld128(_Decimal128, _Decimal128);  _Decimal64 d64divd128(_Decimal128, _Decimal128);
_Decimal64 d64fmad128(_Decimal128, _Decimal128, _Decimal128);  _Decimal64 d64sqrtd128(_Decimal128);

#ifdef __cplusplus
}
#endif
/* Quiet decimal comparisons for the 7.12.17 macros (FIX-P2-MAN115).  Defined in libc
   (libc/src/dfp/math/dfm_qcmp.c), not as static inline functions here: c23cc emits
   unreferenced static inline definitions, and their calls to __c23_isunordereddN would
   then be undefined references for every program linked against a libc built without
   decimal support.  The macros reference them only when a decimal operand selects them. */
int __c23_isgreaterd32(_Decimal32, _Decimal32);  int __c23_isgreaterd64(_Decimal64, _Decimal64);
int __c23_isgreaterd128(_Decimal128, _Decimal128);
int __c23_isgreaterequald32(_Decimal32, _Decimal32);  int __c23_isgreaterequald64(_Decimal64, _Decimal64);
int __c23_isgreaterequald128(_Decimal128, _Decimal128);
int __c23_islessd32(_Decimal32, _Decimal32);  int __c23_islessd64(_Decimal64, _Decimal64);
int __c23_islessd128(_Decimal128, _Decimal128);
int __c23_islessequald32(_Decimal32, _Decimal32);  int __c23_islessequald64(_Decimal64, _Decimal64);
int __c23_islessequald128(_Decimal128, _Decimal128);
int __c23_islessgreaterd32(_Decimal32, _Decimal32);  int __c23_islessgreaterd64(_Decimal64, _Decimal64);
int __c23_islessgreaterd128(_Decimal128, _Decimal128);
#endif /* __DEC32_MANT_DIG__ */

/* Phase 2 (ELEC-500): POSIX/GNU extensions, hidden in strict ISO modes (docs/PHASE2.md). */
#include <bits/features.h>
#if __C23_POSIX_VISIBLE
#include <bits/posix_math.h>
#endif

#endif /* _C23_MATH_H */
