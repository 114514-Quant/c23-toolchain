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
  if (__vx != __vx || __vy != __vy) { volatile float __z = __vx - __vy; (void)__z; return 0; }
  return __vx == __vy;
}
static inline int __c23_iseqsigd(double __x, double __y) {
  volatile double __vx = __x, __vy = __y;
  if (__vx != __vx || __vy != __vy) { volatile double __z = __vx - __vy; (void)__z; return 0; }
  return __vx == __vy;
}
static inline int __c23_iseqsigl(long double __x, long double __y) {
  volatile long double __vx = __x, __vy = __y;
  if (__vx != __vx || __vy != __vy) { volatile long double __z = __vx - __vy; (void)__z; return 0; }
  return __vx == __vy;
}

/* ---- classification macros (7.12.3.1-7.12.3.6) -------------------------- *
 * Dispatch on the size of the (unevaluated) argument; integer arguments
 * fall into the float/double bucket by size and are converted, which matches
 * the standard's "as if converted to double" requirement.
 */
#define fpclassify(x) \
  (sizeof(x) == sizeof(float) ? __c23_fpclassifyf((float)(x)) \
   : sizeof(x) == sizeof(double) ? __c23_fpclassifyd((double)(x)) \
   : __c23_fpclassifyl((long double)(x)))

#define signbit(x) \
  (sizeof(x) == sizeof(float) ? __c23_signbitf((float)(x)) \
   : sizeof(x) == sizeof(double) ? __c23_signbitd((double)(x)) \
   : __c23_signbitl((long double)(x)))

#define iscanonical(x)  ((void)(x), 1)   /* all our formats are canonical */
#define isfinite(x)      (fpclassify(x) < FP_INFINITE)
#define isinf(x)         (fpclassify(x) == FP_INFINITE)
#define isnan(x)         (fpclassify(x) == FP_NAN)
#define isnormal(x)      (fpclassify(x) == FP_NORMAL)
#define issubnormal(x)   (fpclassify(x) == FP_SUBNORMAL)
#define iszero(x)        (fpclassify(x) == FP_ZERO)

#define issignaling(x) \
  (sizeof(x) == sizeof(float) ? __c23_issignalingf((float)(x)) \
   : sizeof(x) == sizeof(double) ? __c23_issignalingd((double)(x)) \
   : __c23_issignalingl((long double)(x)))

/* ---- comparison macros (7.12.14) ---------------------------------------- *
 * The C relational operators are quiet for qNaN operands on this target,
 * which is exactly the required semantics (sNaN inputs are not raised-proof,
 * matching the behavior of the reference oracles).
 */
#define isgreater(x, y)      ((x) > (y))
#define isgreaterequal(x, y) ((x) >= (y))
#define isless(x, y)         ((x) < (y))
#define islessequal(x, y)    ((x) <= (y))
#define islessgreater(x, y)  (((x) < (y)) || ((x) > (y)))

#define isunordered(x, y) \
  _Generic((x) + (y), \
           float: __c23_isunorderedf, double: __c23_isunorderedd, \
           long double: __c23_isunorderedl, default: __c23_isunorderedd)((x), (y))

#define iseqsig(x, y) \
  _Generic((x) + (y), \
           float: __c23_iseqsigf, double: __c23_iseqsigd, \
           long double: __c23_iseqsigl, default: __c23_iseqsigd)((x), (y))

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

/* Phase 2 (ELEC-500): POSIX/GNU extensions, hidden in strict ISO modes (docs/PHASE2.md). */
#include <bits/features.h>
#if __C23_POSIX_VISIBLE
#include <bits/posix_math.h>
#endif

#endif /* _C23_MATH_H */
