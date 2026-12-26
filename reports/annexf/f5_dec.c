/* Annex F probe: F.5/F.6 decimal conversion (printf/strtod correctly rounded) */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <fenv.h>
#include <float.h>
#include <string.h>

static int fails = 0;
#define CHECK(cond, name) do { \
    if (cond) printf("PASS %s\n", (name)); \
    else { printf("FAIL %s\n", (name)); fails++; } } while (0)

static void chk_d(const char *s, double want, const char *name) {
    double got = strtod(s, NULL);
    if (got == want) printf("PASS strtod %s\n", name);
    else {
        union { double d; unsigned long long u; } g = { got }, w = { want };
        printf("FAIL strtod %s: got %016llx want %016llx\n", name, g.u, w.u);
        fails++;
    }
}

int main(void) {
    /* printf %a exactness */
    printf("0.1  = %a (want 0x1.999999999999ap-4)\n", 0.1);
    printf("1e23 = %a (want 0x1.52d02c7e14af6p+76)\n", 1e23);
    printf("min sub = %a (want 0x0.0000000000001p-1022)\n", DBL_TRUE_MIN);
    printf("max = %a (want 0x1.fffffffffffffp+1023)\n", DBL_MAX);
    printf("0.5 = %a, 2^-1022 = %a\n", 0.5, 0x1p-1022);

    /* shortest round-trip: %.17g */
    printf("%.17g %.17g %.17g\n", 0.1, 1e23, 5e-324);
    printf("%.15g %.15g\n", 0.1, 1.0 / 3.0);

    /* ties-to-even in printf */
    printf("%.0f %.0f %.0f %.0f\n", 0.5, 1.5, 2.5, 3.5);   /* 0 2 2 4 */
    printf("%.0f %.0f\n", -0.5, -2.5);                      /* -0 -2 */
    printf("%.1f %.1f\n", 0.25, 0.35);                      /* 0.2 0.3 */
    printf("%.0e\n", 9.5e2);                                /* 1e+03 (both neighbors odd -> larger) */
    printf("%.0e\n", 8.5e2);                                /* 8e+02 (even) */

    /* strtod correctly-rounded vectors (expected from glibc/Python) */
    strtod("0.1", NULL);
    chk_d("0.1", 0x1.999999999999ap-4, "0.1");
    chk_d("1e23", 0x1.52d02c7e14af6p+76, "1e23");
    chk_d("5e-324", 0x0.0000000000001p-1022, "5e-324");
    chk_d("1e-300", 0x1.56e1fc2f8f359p-997, "1e-300");
    chk_d("8.98846567431158e307", 0x1p+1023, "8.98846567431158e307 (=2^1023)");
    chk_d("1.7976931348623157e308", DBL_MAX, "DBL_MAX literal");
    chk_d("2.2250738585072011e-308", 0x0.fffffffffffffp-1022, "near DBL_MIN (hard case)");
    chk_d("0.0000000000000000000000000000000000000001", 0x1.16c262777579cp-133, "1e-40");
    chk_d("1.0000000000000000000000000000000000000000000000001", 1.0, "1+epsilon digits");
    chk_d("1.1920928955078125e-07", 0x1p-23, "exact power of two");
    chk_d("3.14159265358979323846264338327950288", 0x1.921fb54442d18p+1, "pi digits");
    chk_d("-0.0", -0.0, "-0.0");
    chk_d("-1e9999", -HUGE_VAL, "-1e9999 -> -inf");
    chk_d("0x1.8p+3", 12.0, "hex strtod");
    chk_d("0x1p-1074", DBL_TRUE_MIN, "hex subnormal");

    /* scanf */
    double sv;
    sscanf("0.1 1e23", "%la %la", &sv, &(double){0});
    (void)sv;
    double a1, a2;
    sscanf("0.1 1e23", "%lf %lf", &a1, &a2);
    CHECK(a1 == 0x1.999999999999ap-4 && a2 == 0x1.52d02c7e14af6p+76,
          "scanf %lf correctly rounded");

    /* strtod honors rounding mode (C23 7.22.1.3 / F.5) */
    fesetround(FE_DOWNWARD);
    double d_down = strtod("0.1", NULL);
    fesetround(FE_UPWARD);
    double d_up = strtod("0.1", NULL);
    fesetround(FE_TONEAREST);
    double d_near = strtod("0.1", NULL);
    printf("strtod 0.1: near=%a down=%a up=%a\n", d_near, d_down, d_up);
    if (d_down == d_up) printf("NOTE strtod ignores rounding mode\n");
    else printf("NOTE strtod honors rounding mode\n");

    /* printf %f/%e of long double */
    printf("%Lf\n", 0.1L);
    printf("%La\n", 0.1L);

    /* strfromd (C23) */
    char buf[64];
    strfromd(buf, sizeof buf, "%.17g", 0.1);
    printf("strfromd: %s\n", buf);

    printf("F.5 decimal probe done: %d failures\n", fails);
    return fails != 0;
}
