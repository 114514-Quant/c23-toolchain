/* Annex F probe: nearest-integer functions under rounding modes (F.8 / 7.12.14) */
#include <math.h>
#include <fenv.h>
#include <stdio.h>

volatile double v25 = 2.5, v35 = 3.5, vm25 = -2.5, v1 = 1.0, v3 = 3.0;

int main(void) {
    int fails = 0;
#define CHECK(cond, name) do { \
    if (cond) printf("PASS %s\n", (name)); \
    else { printf("FAIL %s\n", (name)); fails++; } } while (0)

    /* default mode: ties to even */
    CHECK(rint(2.5) == 2.0, "rint(2.5) == 2 (nearest-even)");
    CHECK(rint(3.5) == 4.0, "rint(3.5) == 4");
    CHECK(nearbyint(2.5) == 2.0, "nearbyint(2.5) == 2");
    CHECK(roundeven(2.5) == 2.0, "roundeven(2.5) == 2");
    CHECK(round(2.5) == 3.0, "round(2.5) == 3 (away from zero)");
    CHECK(trunc(-2.5) == -2.0, "trunc(-2.5) == -2");
    CHECK(floor(-2.5) == -3.0, "floor(-2.5) == -3");
    CHECK(ceil(-2.5) == -2.0, "ceil(-2.5) == -2");
    CHECK(lrint(2.5) == 2, "lrint(2.5) == 2");
    CHECK(lround(2.5) == 3, "lround(2.5) == 3");

    /* downward */
    fesetround(FE_DOWNWARD);
    CHECK(rint(2.5) == 2.0, "rint(2.5) downward == 2");
    CHECK(rint(-2.1) == -3.0, "rint(-2.1) downward == -3");
    CHECK(nearbyint(2.1) == 2.0, "nearbyint(2.1) downward == 2");
    CHECK(lrint(2.9) == 2, "lrint(2.9) downward == 2");

    /* upward */
    fesetround(FE_UPWARD);
    CHECK(rint(2.1) == 3.0, "rint(2.1) upward == 3");
    CHECK(rint(-2.9) == -2.0, "rint(-2.9) upward == -2");
    CHECK(lrint(2.1) == 3, "lrint(2.1) upward == 3");

    /* toward zero */
    fesetround(FE_TOWARDZERO);
    CHECK(rint(2.9) == 2.0, "rint(2.9) towardzero == 2");
    CHECK(rint(-2.9) == -2.0, "rint(-2.9) towardzero == -2");

    fesetround(FE_TONEAREST);
    /* rint raises inexact, nearbyint does not */
    feclearexcept(FE_ALL_EXCEPT);
    volatile double r = rint(2.5);
    (void)r;
    CHECK(fetestexcept(FE_INEXACT) != 0, "rint(2.5) raises FE_INEXACT");
    feclearexcept(FE_ALL_EXCEPT);
    r = nearbyint(2.5);
    (void)r;
    CHECK(fetestexcept(FE_ALL_EXCEPT) == 0, "nearbyint(2.5) raises nothing");
    /* exact values raise nothing */
    feclearexcept(FE_ALL_EXCEPT);
    r = rint(2.0);
    (void)r;
    CHECK(fetestexcept(FE_ALL_EXCEPT) == 0, "rint(3.0) exact raises nothing");

    printf("nearest-integer probe done: %d failures\n", fails);
    return fails != 0;
}
