/* C23 F.4 conversion matrix, real floating -> signed integer (ELEC-500 MAN116, regression for
   PH3-FLTFIX2).  For float, double and long double sources and signed char/short/int/long targets,
   in every rounding mode: a value in range (-2^N - 1 < x < 2^N) converts to trunc(x) without
   FE_INVALID; an out-of-range value (x <= -2^N - 1, x >= 2^N, NaN, +-Inf) raises FE_INVALID and not
   FE_INEXACT (the resulting value is unspecified and is not checked).  Covers +-0, the exact
   minimum -2^N, -2^N - 0.5 (in range, truncates to -2^N), -2^N - 1, 2^N - 0.5 and 2^N for every
   width, NaN and +-Inf.  No oracle: gcc 13 converts to the narrow types through int and does not
   raise FE_INVALID when only the narrow type overflows. */
// FEATURES: lang.type.float-conv lang.type.nan-inf lang.type.long-double libc.fenv.FE_INVALID libc.fenv.FE_INEXACT libc.fenv.FE_ALL_EXCEPT libc.fenv.feclearexcept libc.fenv.fetestexcept libc.fenv.fesetround libc.fenv.FE_TONEAREST libc.fenv.FE_UPWARD libc.fenv.FE_DOWNWARD libc.fenv.FE_TOWARDZERO libc.math.truncl libc.math.ldexpl libc.math.isnan libc.math.NAN libc.math.INFINITY
// ORACLE: none
#include <fenv.h>
#include <math.h>
#include <stdio.h>
static int bad, total;
#define CHK(TS, TT, BITS, v) do { \
  volatile TS x_ = (v); feclearexcept(FE_ALL_EXCEPT); volatile TT r_ = (TT)x_; \
  int inv_ = !!fetestexcept(FE_INVALID), inx_ = !!fetestexcept(FE_INEXACT); \
  long double lx_ = x_; long double lim_ = ldexpl(1.0L, BITS); \
  int inr_ = !isnan(lx_) && lx_ > -lim_ - 1.0L && lx_ < lim_; total++; \
  if (inr_) { long double t_ = truncl(lx_);  \
    if ((long double)r_ != t_ || inv_) { bad++; printf("BAD in-range %s->%s %Lg: got %Lg inv=%d inx=%d\n", #TS, #TT, lx_, (long double)r_, inv_, inx_); } } \
  else if (!inv_ || inx_) { bad++; printf("BAD out-of-range %s->%s %Lg: inv=%d inx=%d (r=%Lg)\n", #TS, #TT, lx_, inv_, inx_, (long double)r_); } \
} while (0)
#define ALLT(TS, v) do { CHK(TS, signed char, 7, v); CHK(TS, short, 15, v); \
  CHK(TS, int, 31, v); CHK(TS, long, 63, v); } while (0)
static void run_d(double v) { ALLT(double, v); }
static void run_f(float v) { ALLT(float, v); }
static void run_l(long double v) { ALLT(long double, v); }
int main(void)
{
  static const double dv[] = {-1.0, -0.999, -0.5, -0.0, 0.0, 0.5, 0.999, 1.0, 1.5, 1e-300, -1e-300,
    255.0, 255.5, 256.0, -256.0, 65535.0, 65535.5, 65536.0, 2147483648.0, 4294967295.0, 4294967295.5,
    4294967296.0, -4294967296.0, 9223372036854775808.0, 18446744073709549568.0, 18446744073709551616.0,
    1e30, -1e30,
    -128.0, -128.5, -129.0, 127.5, 128.0, -32768.0, -32768.5, -32769.0, 32767.5, 32768.0,
    -2147483648.0, -2147483648.5, -2147483649.0, 2147483647.5, -9223372036854775808.0, -9223372036854777856.0};
  static const long double lv[] = {18446744073709551615.0L, 18446744073709551615.5L, 9223372036854775807.5L, -9223372036854775808.5L, -9223372036854775809.0L, -9223372036854775808.0L};
  static const int modes[4] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
  for (int m = 0; m < 4; m++) {
    if (fesetround(modes[m]) != 0) { puts("fesetround failed"); return 2; }
    for (unsigned i = 0; i < sizeof dv / sizeof dv[0]; i++) { run_d(dv[i]); run_f((float)dv[i]); run_l(dv[i]); }
    for (unsigned i = 0; i < sizeof lv / sizeof lv[0]; i++) run_l(lv[i]);
    run_d(NAN); run_f(NAN); run_l(NAN); run_d(-NAN);
    run_d(INFINITY); run_d(-INFINITY); run_f(INFINITY); run_f(-INFINITY); run_l(INFINITY); run_l(-INFINITY);
  }
  fesetround(FE_TONEAREST);
  printf("f4_signed: %d checks, %d bad\n", total, bad);
  return bad != 0;
}
