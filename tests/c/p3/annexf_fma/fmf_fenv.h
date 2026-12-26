/* Annex F independent test suite — shared declarations (not part of the runner).
 *
 * tests outside tests/c/libc may only include the oracle_rt header subset
 * (lint rule in scripts/lint_tests.py), so <fenv.h> and <math.h> cannot be
 * included here.  The fenv / math entry points used by the suite are declared
 * below, together with the x86-64 constant encodings that glibc and this libc
 * share (SSE MXCSR exception bits 0..5, rounding bits 13..14).
 */
#ifndef FMF_FENV_H
#define FMF_FENV_H
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* opaque environment images, large enough for any x86-64 fenv_t / femode_t */
typedef struct { long long af_q[8]; } af_fenv_t;
typedef struct { long long af_q[8]; } af_fmode_t;

extern int fegetround(void);
extern int fesetround(int);
extern int fetestexcept(int);
extern int feclearexcept(int);
extern int feraiseexcept(int);
extern int fesetexcept(int);
extern int fegetenv(af_fenv_t *);
extern int fesetenv(const af_fenv_t *);
extern int feholdexcept(af_fenv_t *);
extern int feupdateenv(const af_fenv_t *);
extern int fegetmode(af_fmode_t *);
extern int fesetmode(const af_fmode_t *);

#define FE_INVALID    0x01
#define FE_DIVBYZERO  0x04
#define FE_OVERFLOW   0x08
#define FE_UNDERFLOW  0x10
#define FE_INEXACT    0x20
#define FE_ALL_EXCEPT 0x3D
#define FE_TONEAREST  0x0000
#define FE_DOWNWARD   0x0400
#define FE_UPWARD     0x0800
#define FE_TOWARDZERO 0x0C00

extern float  sqrtf(float);
extern double sqrt(double);
extern long double sqrtl(long double);
extern float  fmaf(float, float, float);
extern double fma(double, double, double);
extern long double fmal(long double, long double, long double);
extern double copysign(double, double);
extern int iseqsig(double, double);

/* predicates (no <math.h>: bit inspection via memcpy) */
static int af_isnan(double x)    { return x != x; }
static int af_isnanf(float x)    { return x != x; }
static int af_isnanl(long double x) { return x != x; }
static int af_isinf(double x) {
  unsigned long long b; memcpy(&b, &x, 8);
  return (b & 0x7ff0000000000000ULL) == 0x7ff0000000000000ULL &&
         (b & 0x000fffffffffffffULL) == 0;
}
static int af_isinff(float x) {
  unsigned int b; memcpy(&b, &x, 4);
  return (b & 0x7f800000u) == 0x7f800000u && (b & 0x007fffffu) == 0;
}
static int af_signbit(double x) {
  unsigned long long b; memcpy(&b, &x, 8);
  return (int)(b >> 63);
}
static int af_signbitf(float x) {
  unsigned int b; memcpy(&b, &x, 4);
  return (int)(b >> 31);
}
static int af_signbitl(long double x) {
  unsigned short se; memcpy(&se, (const char *)&x + 8, 2);
  return (int)(se >> 15);
}

/* construct special values from raw bits (deterministic, no literals) */
static double af_mk_d(unsigned long long b) { double x; memcpy(&x, &b, 8); return x; }
static float af_mk_f(unsigned int b) { float x; memcpy(&x, &b, 4); return x; }
static long double af_mk_l(unsigned short se, unsigned long long m) {
  long double x; unsigned short pad = 0;
  memcpy(&x, &m, 8); memcpy((char *)&x + 8, &se, 2); memcpy((char *)&x + 10, &pad, 2);
  return x;
}

/* print a double as its 64-bit pattern */
static void af_d(const char *id, double x) {
  unsigned long long b; memcpy(&b, &x, 8);
  printf("%s d%016llx\n", id, b);
}
/* print a float as its 32-bit pattern */
static void af_f(const char *id, float x) {
  unsigned int b; memcpy(&b, &x, 4);
  printf("%s f%08x\n", id, b);
}
/* print a long double as sign+exponent (16 bits) and 64-bit mantissa */
static void af_l(const char *id, long double x) {
  unsigned long long m; unsigned short se;
  memcpy(&m, &x, 8); memcpy(&se, (const char *)&x + 8, 2);
  printf("%s l%04x%016llx\n", id, se, m);
}
/* integer / flags / predicate lines */
static void af_i(const char *id, long long v) { printf("%s %lld\n", id, v); }
static void af_u(const char *id, unsigned long long v) { printf("%s %llu\n", id, v); }
static void af_x(const char *id, unsigned v)  { printf("%s %x\n", id, v); }
static void af_p(const char *id, int v)       { printf("%s %d\n", id, !!v); }

/* current exception flags as one line */
static void af_flags(const char *id) { printf("%s %x\n", id, fetestexcept(FE_ALL_EXCEPT)); }
/* narrowing operations (C23 7.12.14): double -> float, long double -> float/double */
extern float  fadd(double, double), fsub(double, double);
extern float  fmul(double, double), fdiv(double, double);
extern float  ffma(double, double, double), fsqrt(double);
extern float  faddl(long double, long double), fsubl(long double, long double);
extern float  fmull(long double, long double), fdivl(long double, long double);
extern float  ffmal(long double, long double, long double), fsqrtl(long double);
extern double daddl(long double, long double), dsubl(long double, long double);
extern double dmull(long double, long double), ddivl(long double, long double);
extern double dfmal(long double, long double, long double), dsqrtl(long double);
#endif
