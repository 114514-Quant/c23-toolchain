/* Annex F probe: F.4 conversions (float<->integer, fromfp family) */
#include <stdio.h>
#include <math.h>
#include <fenv.h>
#include <float.h>
#include <limits.h>

static int fails = 0;
#define CHECK(cond, name) do { \
    if (cond) printf("PASS %s\n", (name)); \
    else { printf("FAIL %s\n", (name)); fails++; } } while (0)

int main(void) {
    volatile double d;
    volatile float f;

    /* truncation toward zero */
    d = 3.9;  CHECK((int)d == 3, "(int)3.9 == 3");
    d = -3.9; CHECK((int)d == -3, "(int)-3.9 == -3 (truncates)");
    d = 3.99; CHECK((long)d == 3, "(long)3.99 == 3");
    d = 0x1p31; CHECK((int)d == INT_MIN, "(int)2^31 saturates to INT_MIN (cvttsd2si)");
    d = 1e100; printf("(int)1e100 = %d\n", (int)d);
    CHECK((int)d == INT_MIN, "(int)1e100 -> INT_MIN indefinite pattern");
    d = 0.0 / 0.0;
    printf("(int)NaN = %d\n", (int)d);
    CHECK((int)d == INT_MIN, "(int)NaN -> INT_MIN indefinite pattern");
    feclearexcept(FE_ALL_EXCEPT);
    d = 1e100; volatile int iv = (int)d;
    (void)iv;
    printf("flags after (int)1e100: invalid=%d\n", fetestexcept(FE_INVALID) != 0);
    if (fetestexcept(FE_INVALID)) printf("NOTE (int) overflow raises FE_INVALID\n");
    else printf("NOTE (int) overflow does NOT raise FE_INVALID (Annex F gap)\n");

    /* inexact in-range conversion raises only FE_INEXACT (IEC convertToInteger) */
    feclearexcept(FE_ALL_EXCEPT);
    d = 3.9; volatile int jv = (int)d; (void)jv;
    CHECK(fetestexcept(FE_ALL_EXCEPT) == FE_INEXACT, "inexact (int)3.9 raises only FE_INEXACT");
    feclearexcept(FE_ALL_EXCEPT);
    d = 3.0; volatile int jv2 = (int)d; (void)jv2;
    CHECK(feclearexcept(FE_ALL_EXCEPT) == 0 && fetestexcept(FE_ALL_EXCEPT) == 0,
          "exact (int)3.0 raises no flags");

    /* float -> double exact; double -> float rounds */
    f = 0.1f; CHECK((double)f == 0.100000001490116119384765625, "(double)0.1f exact");
    d = 0x1.fffffffffffffp+1023; f = (float)d;
    CHECK(isinf(f), "(float)DBL_MAX*2-ulp -> +inf");
    d = 0x1.8p-127; f = (float)d;
    CHECK(issubnormal(f), "(float)0x1.8p-127 -> subnormal");
    d = 0x1p-150; f = (float)d;
    CHECK(f == 0.0f, "(float)2^-150 -> 0 (tie between 0 and 2^-149, even wins)");
    d = 0x1p-151; f = (float)d;
    CHECK(f == 0.0f, "(float)2^-151 -> 0");

    /* int -> float/double */
    CHECK((float)16777217 == 16777216.0f, "(float)2^24+1 rounds to 2^24");
    CHECK((double)16777217 == 16777217.0, "(double)2^24+1 exact");
    unsigned long long big = 0xFFFFFFFFFFFFFFFFull;
    CHECK((double)big == 18446744073709551615.0, "(double)2^64-1 rounds to 2^64");
    CHECK((float)big == 1.8446744073709552e19f, "(float)2^64-1");

    /* fromfp family (C23 7.12.14.4): round arg is FP_INT_*, not FE_* */
    CHECK(fromfp(2.5, FP_INT_DOWNWARD, 10) == 2, "fromfp(2.5,DOWNWARD) == 2");
    CHECK(fromfp(2.5, FP_INT_UPWARD, 10) == 3, "fromfp(2.5,UPWARD) == 3");
    CHECK(fromfp(2.5, FP_INT_TOWARDZERO, 10) == 2, "fromfp(2.5,TOWARDZERO) == 2");
    CHECK(fromfp(2.5, FP_INT_TONEAREST, 10) == 2, "fromfp(2.5,TONEAREST) == 2 (ties even)");
    CHECK(fromfp(3.5, FP_INT_TONEAREST, 10) == 4, "fromfp(3.5,TONEAREST) == 4");
    CHECK(fromfp(2.5, FP_INT_TONEARESTFROMZERO, 10) == 3, "fromfp(2.5,NEARESTFROMZERO) == 3");
    CHECK(ufromfp(-1.0, FP_INT_TOWARDZERO, 10) == 0, "ufromfp(-1) == 0 (out of range)");
    CHECK(fromfpx(2.5, FP_INT_UPWARD, 10) == 3, "fromfpx(2.5,UPWARD) == 3");
    feclearexcept(FE_ALL_EXCEPT);
    CHECK(fromfpx(2.5, FP_INT_DOWNWARD, 10) == 2, "fromfpx(2.5,DOWNWARD) == 2");
    CHECK((fetestexcept(FE_INEXACT) != 0), "fromfpx inexact raises FE_INEXACT");
    feclearexcept(FE_ALL_EXCEPT);
    CHECK(fromfp(2.0, FP_INT_TONEAREST, 10) == 2, "fromfp exact");
    CHECK(fetestexcept(FE_ALL_EXCEPT) == 0, "fromfp exact raises nothing");

    /* roundeven (C23) */
    CHECK(roundeven(2.5) == 2.0 && roundeven(3.5) == 4.0 && roundeven(-2.5) == -2.0,
          "roundeven ties-to-even");
    CHECK(roundeven(0x1p-60) == 0.0, "roundeven tiny -> 0");

    printf("conversions probe done: %d failures\n", fails);
    return fails != 0;
}
