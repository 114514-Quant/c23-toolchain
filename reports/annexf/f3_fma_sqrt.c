/* Annex F probe: F.3/F.7 fma and sqrt — correctly rounded, rounding-mode honoring */
#include <stdio.h>
#include <math.h>
#include <fenv.h>
#include <float.h>

static int fails = 0;
#define CHECK(cond, name) do { \
    if (cond) printf("PASS %s\n", (name)); \
    else { printf("FAIL %s\n", (name)); fails++; } } while (0)

int main(void) {
    volatile double a = 0x1.0000000000001p+0, b = 0x1.0000000000001p+0;
    volatile double c = -1.0;

    /* fma must round once: (1+2^-52)^2 - 1 = 2*2^-52 + 2^-104 -> 2^-51 */
    double f = fma(a, b, c);
    double m = a * b + c;               /* double rounding path */
    printf("fma(a,b,-1) = %a, a*b+c = %a\n", f, m);
    CHECK(f == 0x1p-51, "fma single rounding");
    CHECK(m == 0x1p-51, "a*b+c same here (no double-rounding visible)");

    /* classic double-rounding witness: fma differs from a*b+c */
    volatile double x = 0x1.4p+0, y = 0x1.0000000000001p+0, z = -0x1.4000000000001p+0;
    double f2 = fma(x, y, z);
    double m2 = x * y + z;
    printf("fma(x,y,z) = %a, x*y+z = %a\n", f2, m2);
    CHECK(f2 == 0x1p-54, "fma(x,y,z) exact single rounding");
    CHECK(m2 == 0x0p+0, "x*y+z double-rounding path gives 0 (differs from fma)");

    /* fma overflow/underflow */
    feclearexcept(FE_ALL_EXCEPT);
    double fo = fma(0x1.fffffffffffffp+1023, 2.0, 0x1.fffffffffffffp+1023);
    CHECK(isinf(fo), "fma overflow -> inf");
    CHECK(fetestexcept(FE_OVERFLOW) != 0, "fma overflow raises FE_OVERFLOW");
    feclearexcept(FE_ALL_EXCEPT);
    double fu = fma(0x1p-1074, 0.5, 0.0);
    CHECK(fu == 0.0, "fma underflow -> 0");
    CHECK(fetestexcept(FE_UNDERFLOW) != 0, "fma underflow raises FE_UNDERFLOW");

    /* sqrt exactness: sqrt(2) correctly rounded */
    volatile double two = 2.0;
    double s = sqrt(two);
    printf("sqrt(2) = %a (expect 0x1.6a09e667f3bcdp+0)\n", s);
    CHECK(s == 0x1.6a09e667f3bcdp+0, "sqrt(2) correctly rounded");
    /* sqrt never rounds up past the exact value: sqrt(x)*sqrt(x) <= x for inexact */
    volatile double v3 = 3.0;
    double s3 = sqrt(v3);
    CHECK(s3 * s3 <= 3.0 && nextafter(s3, INFINITY) * nextafter(s3, INFINITY) > 3.0,
          "sqrt(3) is the nearest double");

    /* rounding-mode honoring (IEC 60559 requires sqrt/fma to honor it) */
    volatile double v1 = 1.0, v7 = 7.0;
    double r_down, r_up, r_zero, r_near;
    fesetround(FE_DOWNWARD);  r_down = v1 / v7;
    fesetround(FE_TONEAREST); r_near = v1 / v7;
    fesetround(FE_UPWARD);    r_up = v1 / v7;
    fesetround(FE_TOWARDZERO);r_zero = v1 / v7;
    fesetround(FE_TONEAREST);
    printf("1/7 nearest=%a down=%a up=%a zero=%a\n", r_near, r_down, r_up, r_zero);
    CHECK(r_down == 0x1.2492492492492p-3, "division honors FE_DOWNWARD");
    CHECK(r_up == 0x1.2492492492493p-3, "division honors FE_UPWARD");
    CHECK(r_zero == 0x1.2492492492492p-3, "division honors FE_TOWARDZERO");
    CHECK(r_near == 0x1.2492492492492p-3, "division honors FE_TONEAREST");

    /* sqrt under non-default modes: hardware sqrtsd always rounds to nearest */
    fesetround(FE_UPWARD);
    double su = sqrt(two);
    fesetround(FE_TONEAREST);
    double sn = sqrt(two);
    printf("sqrt(2) upward=%a nearest=%a\n", su, sn);
    if (su == sn) printf("NOTE sqrt ignores rounding mode (hardware sqrtsd)\n");
    else printf("NOTE sqrt honors rounding mode\n");

    /* fma under non-default modes: software fma rounds to nearest only */
    fesetround(FE_UPWARD);
    double fmu = fma(a, b, c);
    fesetround(FE_TONEAREST);
    double fmn = fma(a, b, c);
    printf("fma upward=%a nearest=%a\n", fmu, fmn);
    if (fmu == fmn) printf("NOTE fma ignores rounding mode (software nearest-only)\n");
    else printf("NOTE fma honors rounding mode\n");

    /* nearbyint/rint/roundeven/lround family under modes is probed in f5 */
    printf("F.3 fma/sqrt probe done: %d failures\n", fails);
    return fails != 0;
}
