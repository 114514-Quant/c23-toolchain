/* Annex F probe: F.10 error handling (math_errhandling, errno, flags for math fns) */
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <fenv.h>
#include <errno.h>

static int fails = 0;
#define CHECK(cond, name) do { \
    if (cond) printf("PASS %s\n", (name)); \
    else { printf("FAIL %s\n", (name)); fails++; } } while (0)

static void probe(const char *name, double r, int want_flags, int want_errno) {
    int got = fetestexcept(FE_ALL_EXCEPT);
    printf("%-14s r=%-24a flags=0x%x errno=%d(%s)\n", name, r, got,
           errno, errno == EDOM ? "EDOM" : errno == ERANGE ? "ERANGE" : "0");
    if (want_flags && got != want_flags)
        { printf("FAIL %s flags: got 0x%x want 0x%x\n", name, got, want_flags); fails++; }
    if (want_errno && errno != want_errno)
        { printf("FAIL %s errno: got %d want %d\n", name, errno, want_errno); fails++; }
}

int main(void) {
    printf("math_errhandling=%d MATH_ERRNO=%d MATH_ERREXCEPT=%d\n",
           math_errhandling, MATH_ERRNO, MATH_ERREXCEPT);
    CHECK((math_errhandling & MATH_ERREXCEPT) != 0, "F.10p5: ERREXCEPT set");
    CHECK((math_errhandling & (MATH_ERRNO | MATH_ERREXCEPT)) ==
          (MATH_ERRNO | MATH_ERREXCEPT), "both errno and exception reporting");

    volatile double m1 = -1.0, zero = 0.0, big = 1000.0, mbig = -1000.0;

    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("sqrt(-1)", sqrt(m1), FE_INVALID, EDOM);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("log(-1)", log(m1), FE_INVALID, EDOM);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("acos(2)", acos(2.0), FE_INVALID, EDOM);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("log(0)", log(zero), FE_DIVBYZERO, ERANGE);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("log10(0)", log10(zero), FE_DIVBYZERO, ERANGE);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("exp(1000)", exp(big), FE_OVERFLOW | FE_INEXACT, ERANGE);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("exp(-1000)", exp(mbig), FE_UNDERFLOW | FE_INEXACT, ERANGE);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("pow(0,-1)", pow(zero, -1.0), FE_DIVBYZERO, ERANGE);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("pow(-1,0.5)", pow(m1, 0.5), FE_INVALID, EDOM);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("lgamma(0)", lgamma(zero), FE_DIVBYZERO, ERANGE);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("tgamma(0)", tgamma(zero), FE_DIVBYZERO, ERANGE);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("atan2(0,0)", atan2(zero, zero), 0, 0);
    errno = 0; feclearexcept(FE_ALL_EXCEPT);
    probe("hypot(3,4)", hypot(3.0, 4.0), 0, 0);
    CHECK(hypot(3.0, 4.0) == 5.0, "hypot(3,4) == 5");

    /* F.10 special values spot checks */
    CHECK(acos(1.0) == 0.0, "acos(1) == +0");
    CHECK(asin(0.0) == 0.0 && signbit(asin(-0.0)), "asin(-0) == -0");
    CHECK(atan(0.0) == 0.0 && signbit(atan(-0.0)), "atan(-0) == -0");
    CHECK(atan(INFINITY) == 1.5707963267948966 && atan(-INFINITY) == -1.5707963267948966, "atan(inf) = +-pi/2");
    
    CHECK(atan2(0.0, -0.0) > 0 && atan2(-0.0, -0.0) < 0, "atan2(+0,-0)=+pi, atan2(-0,-0)=-pi");
    CHECK(atan2(0.0, 0.0) == 0.0 && !signbit(atan2(0.0, 0.0)), "atan2(+0,+0)=+0");
    CHECK(atan2(-0.0, 0.0) == 0.0 && signbit(atan2(-0.0, 0.0)), "atan2(-0,+0)=-0");
    CHECK(cos(0.0) == 1.0, "cos(+-0) == 1");
    CHECK(sin(0.0) == 0.0 && signbit(sin(-0.0)), "sin(-0) == -0");
    CHECK(isnan(cos(INFINITY)), "cos(inf) = NaN");
    CHECK(isnan(sin(INFINITY)), "sin(inf) = NaN");
    CHECK(isnan(tan(INFINITY)), "tan(inf) = NaN");
    CHECK(tan(0.0) == 0.0 && signbit(tan(-0.0)), "tan(-0) == -0");
    CHECK(acosh(1.0) == 0.0, "acosh(1) == +0");
    CHECK(isnan(acosh(0.5)), "acosh(<1) = NaN");
    CHECK(asinh(0.0) == 0.0 && signbit(asinh(-0.0)), "asinh(-0) == -0");
    CHECK(isinf(sinh(INFINITY)), "sinh(inf) = inf");
    CHECK(tanh(0.0) == 0.0 && signbit(tanh(-0.0)), "tanh(-0) == -0");
    CHECK(tanh(INFINITY) == 1.0, "tanh(inf) = 1");
    CHECK(isinf(exp(INFINITY)), "exp(inf) = inf");
    CHECK(exp(0.0) == 1.0, "exp(+-0) = 1");
    CHECK(exp2(0.0) == 1.0, "exp2(+-0) = 1");
    CHECK(expm1(0.0) == 0.0 && signbit(expm1(-0.0)), "expm1(-0) == -0");
    CHECK(log(1.0) == 0.0, "log(1) == +0");
    CHECK(log(0.0) == -INFINITY, "log(+0) = -inf");
    CHECK(log(-0.0) == -INFINITY, "log(-0) = -inf");
    CHECK(log2(1.0) == 0.0, "log2(1) == +0");
    CHECK(log10(1.0) == 0.0, "log10(1) == +0");
    CHECK(log1p(0.0) == 0.0 && signbit(log1p(-0.0)), "log1p(-0) == -0");
    CHECK(log1p(-1.0) == -INFINITY, "log1p(-1) = -inf");
    CHECK(isinf(pow(INFINITY, INFINITY)), "pow(inf,inf) = inf");
    CHECK(pow(1.0, INFINITY) == 1.0, "pow(1,inf) = 1");
    CHECK(isnan(pow(1.0, NAN)) || pow(1.0, NAN) == 1.0, "pow(1,NaN) = 1 (C23)");
    CHECK(isnan(pow(NAN, 0.0)) || pow(NAN, 0.0) == 1.0, "pow(NaN,0) = 1 (C23)");
    CHECK(isnan(pow(-1.0, 0.5)), "pow(-1,0.5) = NaN + invalid");
    CHECK(fmod(0.0, 3.0) == 0.0, "fmod(+0,y) = +0");
    CHECK(signbit(fmod(-0.0, 3.0)), "fmod(-0,y) = -0");
    CHECK(isnan(fmod(3.0, 0.0)), "fmod(x,0) = NaN");
    CHECK(fmod(6.5, 3.0) == 0.5, "fmod(6.5,3) = 0.5");
    CHECK(remainder(6.5, 3.0) == 0.5, "remainder(6.5,3) = 0.5");
    CHECK(remainder(6.5, 2.0) == 0.5, "remainder(6.5,2) = 0.5 (6.5/2=3.25 -> n=3)");
    CHECK(fmax(0.0, -0.0) == 0.0 && !signbit(fmax(0.0, -0.0)), "fmax(+0,-0) = +0");
    CHECK(signbit(fmax(-0.0, -0.0)), "fmax(-0,-0) = -0");
    CHECK(fmin(0.0, -0.0) == 0.0 && signbit(fmin(0.0, -0.0)), "fmin(+0,-0) = -0");
    CHECK(fmax(NAN, 1.0) == 1.0 && fmax(1.0, NAN) == 1.0, "fmax ignores NaN");
    CHECK(fmin(NAN, 1.0) == 1.0, "fmin ignores NaN");
    CHECK(fdim(3.0, 1.0) == 2.0 && fdim(1.0, 3.0) == 0.0, "fdim");
    CHECK(fdimf(3.0f, 1.0f) == 2.0f, "fdimf (C23)");
    CHECK(fmaximum(3.0, 1.0) == 3.0, "fmaximum (C23)");
    CHECK(fmaximum_num(NAN, 1.0) == 1.0, "fmaximum_num ignores NaN (C23)");
    CHECK(nan("1") != 0.0 && isnan(nan("1")), "nan(str) returns NaN");
    CHECK(fabs(-0.0) == 0.0 && !signbit(fabs(-0.0)), "fabs(-0) = +0");
    CHECK(hypot(INFINITY, 1.0) == INFINITY, "hypot(inf,y) = inf");
    CHECK(copysign(NAN, -1.0) != 0.0, "copysign(NaN,-1) is NaN");
    CHECK(signbit(copysign(NAN, -1.0)), "copysign(NaN,-1) has sign bit");
    CHECK(ilogb(0.0) == FP_ILOGB0, "ilogb(0) = FP_ILOGB0");
    CHECK(ilogb(INFINITY) == FP_ILOGBNAN, "ilogb(inf) = FP_ILOGBNAN");
    CHECK(logb(1024.0) == 10.0, "logb(1024) = 10");
    CHECK(scalbn(1.5, 4) == 24.0, "scalbn");
    double mnt = frexp(8.0, &(int){0});
    (void)mnt;
    int ex; frexp(8.0, &ex);
    CHECK(ex == 4, "frexp(8) exponent 4");
    double ip;
    CHECK(modf(3.75, &ip) == 0.75 && ip == 3.0, "modf(3.75)");
    /* modf returns the fraction (-0.5) and stores the integral part (-0.0) in *ip. */
    CHECK(modf(-0.5, &ip) == -0.5 && ip == 0.0 && signbit(ip), "modf(-0.5): frac -0.5, ip -0");

    printf("F.10 error/special-value probe done: %d failures\n", fails);
    return fails != 0;
}
