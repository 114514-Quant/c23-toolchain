/* Annex F probe: F.9 optimization — same file compiled at -O0 and -O2; outputs must match.
 * Also probes translation-time constant folding (F.8.5/F.8.6/F.9.5). */
#include <stdio.h>
#include <fenv.h>
#include <float.h>
#include <math.h>
#include <string.h>

static int fails = 0;
#define CHECK(cond, name) do { \
    if (cond) printf("PASS %s\n", (name)); \
    else { printf("FAIL %s\n", (name)); fails++; } } while (0)

/* static initializers are folded at translation time (F.8.6) */
static double s_third = 1.0 / 3.0;
/* NOTE: static double s_nan = 0.0/0.0; does NOT compile (initializer not folded) - see F.8.5 finding */
static double s_tiny = 1e-320;              /* subnormal constant */

int main(void) {
    volatile double x = 0x1p-53, one = 1.0, zero = 0.0, nzero = -0.0;
    volatile double inf = INFINITY, nan_ = NAN;

    /* x*0.0 must not fold to 0.0 */
    double r1 = inf * 0.0;
    CHECK(isnan(r1), "inf*0.0 is NaN at this opt level");
    /* x*0.0 sign: -0.0 * ... */
    double r2 = nzero * 0.0;
    CHECK(r2 == 0.0 && signbit(r2), "(-0)*0 keeps -0");
    /* x/x must not fold to 1 */
    double r3 = zero / zero;
    CHECK(isnan(r3), "0/0 is NaN");
    feclearexcept(FE_ALL_EXCEPT);
    double r1b = inf * 0.0;
    CHECK(fetestexcept(FE_INVALID) != 0, "inf*0.0 raises FE_INVALID at runtime");
    /* x+0.0 must not fold (sign of zero) */
    double r3b = nzero + 0.0;
    CHECK(r3b == 0.0 && !signbit(r3b), "(-0)+0 = +0 (round nearest)");
    /* (x+1)-1 must not fold to x */
    double r4 = (x + one) - one;
    CHECK(r4 == 0.0, "(2^-53+1)-1 == 0 (ties-even, not folded)");
    /* relational sense with NaN */
    volatile double a = NAN, b = 1.0;
    int took_else = 0;
    if (a < b) took_else = 0; else took_else = 1;
    CHECK(took_else, "if (NaN < 1) else-branch taken");
    /* loop side effects not removed (F.9.2): flags from a loop body division */
    feclearexcept(FE_ALL_EXCEPT);
    volatile double d1 = 1.0;
    for (int i = 0; i < 3; i++) d1 / 0.0;
    CHECK(fetestexcept(FE_DIVBYZERO) != 0, "loop-body 1/0 flags survive");

    /* translation-time folding checks (F.8.5/F.8.6) */
    double rt_third = 1.0 / 3.0;
    CHECK(memcmp(&s_third, &rt_third, sizeof s_third) == 0,
          "static 1/3 == runtime 1/3 (same rounding)");
    printf("static 1/3 = %a runtime 1/3 = %a\n", s_third, rt_third);
    CHECK(s_tiny > 0 && s_tiny < DBL_MIN, "static 1e-320 subnormal");
    /* automatic initializer 0.0/0.0: F.8.5 says raises at runtime (FENV_ACCESS on);
       with FENV_ACCESS off the implementation may fold. Record what happens. */
    feclearexcept(FE_ALL_EXCEPT);
    double auto_nan = 0.0 / 0.0;
    int raised = fetestexcept(FE_INVALID) != 0;
    printf("NOTE automatic 0.0/0.0: raised FE_INVALID = %d\n", raised);
    CHECK(isnan(auto_nan), "automatic 0/0 is NaN");
    /* constexpr-style: static float array element from double expr */
    static float sf = 1.0f / 3.0f;
    volatile float vf3 = 1.0f, vf1 = 3.0f;
    float rf = vf3 / vf1;
    CHECK(sf == rf, "static float 1/3 == runtime float 1/3");

    printf("F.9 opt probe done: %d failures\n", fails);
    return fails != 0;
}
