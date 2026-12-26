/* Annex F probe: F.3 Operators (arithmetic on special values, comparisons, flags) */
#include <stdio.h>
#include <math.h>
#include <fenv.h>
#include <float.h>

static int fails = 0;
#define CHECK(cond, name) do { \
    if (cond) printf("PASS %s\n", (name)); \
    else { printf("FAIL %s\n", (name)); fails++; } } while (0)

static void show(const char *name, double x) {
    union { double d; unsigned long long u; } z = { x };
    printf("%-24s = %016llx  %s%s%s%s\n", name, z.u,
           isinf(x) ? "inf " : "", isnan(x) ? "nan " : "",
           iszero(x) ? (signbit(x) ? "-0" : "+0") : "   ",
           issubnormal(x) ? "sub" : "   ");
}

int main(void) {
    feclearexcept(FE_ALL_EXCEPT);
    volatile double inf = INFINITY, ninf = -INFINITY, nan = NAN, zero = 0.0;
    volatile double one = 1.0, mone = -1.0, three = 3.0;

    /* F.3 arithmetic on infinities */
    show("inf + inf", inf + inf);
    show("inf - inf", inf - inf);
    show("inf * 0", inf * zero);
    show("inf / inf", inf / inf);
    show("1 / 0", one / zero);
    show("-1 / 0", mone / zero);
    show("0 / 0", zero / zero);
    show("inf + 1", inf + one);
    show("-inf + -inf", ninf + ninf);
    CHECK(isinf(inf + inf) && !signbit(inf + inf), "inf+inf = +inf");
    CHECK(isnan(inf - inf), "inf-inf = NaN");
    CHECK(fetestexcept(FE_INVALID) != 0, "inf-inf raises FE_INVALID");
    CHECK(isinf(one / zero) && !signbit(one / zero), "1/0 = +inf");
    CHECK(isinf(mone / zero) && signbit(mone / zero), "-1/0 = -inf");
    CHECK(fetestexcept(FE_DIVBYZERO) != 0, "1/0 raises FE_DIVBYZERO");
    CHECK(isnan(inf * zero) && isnan(inf / inf) && isnan(zero / zero),
          "inf*0, inf/inf, 0/0 are NaN");
    CHECK(fetestexcept(FE_INVALID) != 0, "inf*0 raises FE_INVALID");

    /* NaN propagation and quieting */
    feclearexcept(FE_ALL_EXCEPT);
    volatile double q = nan + one;
    CHECK(isnan(q), "NaN+1 = NaN");
    CHECK(!issignaling(q), "NaN+1 result is quiet");
    CHECK(fetestexcept(FE_INVALID) == 0, "qNaN arithmetic raises nothing");
    show("nan+1", q);
    volatile double s = DBL_SNAN;
    volatile double sq = s + one;
    CHECK(isnan(sq) && !issignaling(sq), "sNaN+1 quiets to qNaN");
    CHECK(fetestexcept(FE_INVALID) != 0, "sNaN arithmetic raises FE_INVALID");
    show("sNaN+1", sq);

    /* overflow / underflow with flags */
    feclearexcept(FE_ALL_EXCEPT);
    volatile double big = 0x1.fffffffffffffp+1023;
    double ov = big * 2.0;
    CHECK(isinf(ov) && !signbit(ov), "max*2 = +inf");
    CHECK(fetestexcept(FE_OVERFLOW) != 0, "overflow raises FE_OVERFLOW");
    CHECK(fetestexcept(FE_INEXACT) != 0, "overflow also raises FE_INEXACT");
    feclearexcept(FE_ALL_EXCEPT);
    volatile double dmin = DBL_MIN;
    double un = dmin / 3.0;            /* inexact subnormal result */
    (void)un;
    CHECK(issubnormal(un), "DBL_MIN/3 is subnormal");
    CHECK(fetestexcept(FE_UNDERFLOW) != 0, "underflow raises FE_UNDERFLOW");
    CHECK(fetestexcept(FE_INEXACT) != 0, "underflow also raises FE_INEXACT");

    /* exact ops raise nothing */
    feclearexcept(FE_ALL_EXCEPT);
    volatile double two = 2.0, four = 4.0;
    double e1 = two * two, e2 = four - two, e3 = one / two;
    CHECK(e1 == 4.0 && e2 == 2.0 && e3 == 0.5, "exact arithmetic correct");
    CHECK(fetestexcept(FE_ALL_EXCEPT) == 0, "exact arithmetic raises no flags");

    /* comparisons: F.9.4 sense preserved; quiet vs signaling */
    volatile double vnan = NAN, v1 = 1.0;
    CHECK(!(vnan < v1) && !(vnan > v1) && !(vnan <= v1) && !(vnan >= v1)
          && !(vnan == v1) && (vnan != v1), "NaN comparisons: all false except !=");
    CHECK(!(vnan < vnan) && (vnan != vnan), "NaN != NaN is true");
    CHECK(isunordered(vnan, v1), "isunordered(NaN,1) true");
    CHECK(!isgreater(vnan, v1) && !isless(vnan, v1), "isgreater/isless false on NaN");
    feclearexcept(FE_ALL_EXCEPT);
    int r = (vnan < v1);
    (void)r;
    CHECK(fetestexcept(FE_INVALID) != 0, "NaN < 1 raises FE_INVALID (ucomis)");
    feclearexcept(FE_ALL_EXCEPT);
    r = isgreater(vnan, v1);
    (void)r;
    CHECK(fetestexcept(FE_INVALID) == 0, "isgreater(NaN,1) is quiet (no FE_INVALID)");
    feclearexcept(FE_ALL_EXCEPT);
    r = iseqsig(vnan, v1);
    (void)r;
    CHECK(fetestexcept(FE_INVALID) != 0, "iseqsig(NaN,1) raises FE_INVALID");

    /* signed zero arithmetic (F.9.3 examples) */
    volatile double nzero = -0.0;
    CHECK(!signbit(zero + nzero), "(+0)+(-0) = +0");
    CHECK(signbit(nzero + nzero), "(-0)+(-0) = -0");
    CHECK(!signbit(zero - nzero), "(+0)-(-0) = +0");
    CHECK(signbit(nzero - zero), "(-0)-(+0) = -0");
    CHECK(isinf(one / nzero) && signbit(one / nzero), "1/-0 = -inf");
    /* note: (-0)*(-0) = +0 */
    CHECK(!signbit(nzero * nzero), "(-0)*(-0) = +0");
    CHECK(!signbit(nzero + zero), "(-0)+(+0) = +0 (round nearest)");

    /* fabs/copysign/negation on special values */
    volatile double nz = -0.0;
    CHECK(!signbit(fabs(nz)), "fabs(-0) = +0");
    CHECK(!signbit(-nz), "-(-0) = +0");
    double cs = copysign(zero, mone);
    CHECK(signbit(cs), "copysign(+0,-1) = -0");
    double cs2 = copysign(inf, nz);
    CHECK(signbit(cs2) && isinf(cs2), "copysign(inf,-0) = -inf");
    show("copysign(+0,-1)", cs);

    /* sqrt special values (F.3 / IEC 60559) */
    feclearexcept(FE_ALL_EXCEPT);
    CHECK(sqrt(zero) == 0.0 && !signbit(sqrt(zero)), "sqrt(+0) = +0");
    CHECK(sqrt(nz) == 0.0 && signbit(sqrt(nz)), "sqrt(-0) = -0");
    CHECK(isinf(sqrt(inf)), "sqrt(+inf) = +inf");
    CHECK(isnan(sqrt(mone)), "sqrt(-1) = NaN");
    CHECK(fetestexcept(FE_INVALID) != 0, "sqrt(-1) raises FE_INVALID");
    CHECK(isnan(sqrt(vnan)), "sqrt(NaN) = NaN");
    CHECK(sqrt(4.0) == 2.0, "sqrt(4) = 2");

    /* fma special values */
    feclearexcept(FE_ALL_EXCEPT);
    CHECK(fma(inf, inf, ninf) != 0 && isnan(fma(inf, inf, ninf)),
          "fma(inf,inf,-inf) = NaN");
    CHECK(fetestexcept(FE_INVALID) != 0, "fma(inf,inf,-inf) raises FE_INVALID");
    feclearexcept(FE_ALL_EXCEPT);
    CHECK(isnan(fma(zero, inf, one)), "fma(0,inf,1) = NaN (matches glibc)");
    CHECK(fma(nz, nzero, one) == 1.0, "fma(-0,-0,1) = 1");
    CHECK(!signbit(fma(nz, one, zero)) && fma(nz, one, zero) == 0.0,
          "fma(-0,1,+0) = +0 (round nearest)");
    CHECK(fma(one, two, three) == 5.0, "fma(1,2,3) = 5");

    printf("F.3 probe done: %d failures\n", fails);
    return fails != 0;
}
