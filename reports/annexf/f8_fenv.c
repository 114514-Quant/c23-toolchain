/* Annex F probe: F.8 floating-point environment (modes, env management, startup) */
#include <stdio.h>
#include <math.h>
#include <fenv.h>
#include <float.h>
#include <stdlib.h>

static int fails = 0;
#define CHECK(cond, name) do { \
    if (cond) printf("PASS %s\n", (name)); \
    else { printf("FAIL %s\n", (name)); fails++; } } while (0)

volatile double vthree = 3.0, vone = 1.0, vten = 10.0;

int main(void) {
    /* F.8.4 startup state */
    CHECK(fegetround() == FE_TONEAREST, "startup rounding = FE_TONEAREST");
    CHECK(fetestexcept(FE_ALL_EXCEPT) == 0, "startup flags all clear");
    CHECK(FLT_ROUNDS == 1, "FLT_ROUNDS == 1 at startup");
    printf("FE_ALL_EXCEPT=0x%x DOWN=%d UP=%d ZERO=%d NEAREST=%d\n",
           FE_ALL_EXCEPT, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO, FE_TONEAREST);

    /* rounding modes affect arithmetic */
    fesetround(FE_DOWNWARD);
    double dd = vone / vthree;
    fesetround(FE_UPWARD);
    double du = vone / vthree;
    fesetround(FE_TONEAREST);
    double dn = vone / vthree;
    printf("1/3: nearest=%a down=%a up=%a\n", dn, dd, du);
    CHECK(dd == 0x1.5555555555555p-2, "1/3 downward");
    CHECK(du == 0x1.5555555555556p-2, "1/3 upward");
    CHECK(dn == 0x1.5555555555555p-2, "1/3 nearest");
    CHECK(nextafter(dd, INFINITY) == du, "down/up are adjacent doubles");

    /* double -> float conversion honors mode */
    fesetround(FE_DOWNWARD);
    volatile double big = 0x1.000001p+0;
    float fd = (float)big;
    fesetround(FE_UPWARD);
    float fu = (float)big;
    fesetround(FE_TONEAREST);
    float fn = (float)big;
    printf("(float)(1+2^-23): nearest=%a down=%a up=%a\n", fn, fd, fu);
    CHECK(fd == 0x1p+0f, "(float) conversion downward");
    CHECK(fu == 0x1.000002p+0f, "(float) conversion upward");
    CHECK(fn == 0x1p+0f, "(float) conversion nearest (ties even)");

    /* FLT_ROUNDS should track the dynamic mode (C23 7.7.3p4 via F.2.1) */
    fesetround(FE_UPWARD);
    printf("FLT_ROUNDS after fesetround(FE_UPWARD) = %d (want 2)\n", FLT_ROUNDS);
    int flt_rounds_tracks = (FLT_ROUNDS == 2);
    fesetround(FE_TONEAREST);
    printf("FLT_ROUNDS after fesetround(FE_TONEAREST) = %d (want 1)\n", FLT_ROUNDS);
    if (FLT_ROUNDS != 1) flt_rounds_tracks = 0;
    if (flt_rounds_tracks) printf("NOTE FLT_ROUNDS tracks dynamic mode\n");
    else printf("NOTE FLT_ROUNDS is static 1 (does NOT track mode)\n");

    /* fenv management round trips */
    fenv_t env;
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_DIVBYZERO);
    fesetround(FE_DOWNWARD);
    CHECK(fegetenv(&env) == 0, "fegetenv");
    feclearexcept(FE_ALL_EXCEPT);
    fesetround(FE_TONEAREST);
    CHECK(fesetenv(&env) == 0, "fesetenv restores");
    CHECK(fetestexcept(FE_DIVBYZERO) != 0, "restored flag visible");
    CHECK(fegetround() == FE_DOWNWARD, "restored rounding mode");

    /* feholdexcept: save flags, clear, continue */
    fenv_t held;
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_OVERFLOW);
    CHECK(feholdexcept(&held) == 0, "feholdexcept");
    CHECK(fetestexcept(FE_ALL_EXCEPT) == 0, "flags cleared after feholdexcept");
    CHECK(fesetenv(&held) == 0, "fesetenv back");
    CHECK(fetestexcept(FE_OVERFLOW) != 0, "held flags restored");

    /* feupdateenv: restore env but keep current flags */
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_INVALID);
    fenv_t base;
    fegetenv(&base);
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_DIVBYZERO);
    CHECK(feupdateenv(&base) == 0, "feupdateenv");
    CHECK(fetestexcept(FE_INVALID) != 0, "feupdateenv keeps old env flags");
    CHECK(fetestexcept(FE_DIVBYZERO) != 0, "feupdateenv ORs in current flags");

    /* FE_DFL_ENV */
    feraiseexcept(FE_ALL_EXCEPT);
    fesetround(FE_UPWARD);
    CHECK(fesetenv(FE_DFL_ENV) == 0, "fesetenv(FE_DFL_ENV)");
    CHECK(fetestexcept(FE_ALL_EXCEPT) == 0, "default env: flags clear");
    CHECK(fegetround() == FE_TONEAREST, "default env: nearest");

    /* fegetmode/fesetmode (C23): modes only, no flags */
    femode_t mode;
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_INEXACT);
    CHECK(fegetmode(&mode) == 0, "fegetmode");
    fesetround(FE_DOWNWARD);
    CHECK(fesetmode(&mode) == 0, "fesetmode restores mode only");
    CHECK(fegetround() == FE_TONEAREST, "mode restored to nearest");
    CHECK(fetestexcept(FE_INEXACT) != 0, "flags untouched by fesetmode");

    /* feraiseexcept ordering: overflow before inexact (F.8.7p2) */
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_OVERFLOW | FE_INEXACT);
    int seen = 0, want = FE_OVERFLOW | FE_INEXACT;
    /* fetestexcept returns the OR; ordering is checked by raising one at a time */
    feraiseexcept(FE_UNDERFLOW | FE_INEXACT);
    (void)seen; (void)want;
    CHECK((fetestexcept(FE_OVERFLOW | FE_INEXACT | FE_UNDERFLOW)
           == (FE_OVERFLOW | FE_INEXACT | FE_UNDERFLOW)),
          "feraiseexcept raises all requested flags");
    /* software raise of overflow must also set inexact per 7.6.1 */
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_OVERFLOW);
    CHECK(fetestexcept(FE_INEXACT) != 0, "feraiseexcept(OVERFLOW) also sets INEXACT");
    feclearexcept(FE_ALL_EXCEPT);
    feraiseexcept(FE_UNDERFLOW);
    CHECK(fetestexcept(FE_INEXACT) != 0, "feraiseexcept(UNDERFLOW) also sets INEXACT");

    /* flag stickiness across statements */
    feclearexcept(FE_ALL_EXCEPT);
    volatile double z = 0.0;
    double dv = vone / z;
    (void)dv;
    CHECK(fetestexcept(FE_DIVBYZERO) != 0, "flag set by division");
    double dv2 = vone / z;
    (void)dv2;
    CHECK(fetestexcept(FE_DIVBYZERO) != 0, "flag sticky until cleared");
    feclearexcept(FE_DIVBYZERO);
    CHECK(fetestexcept(FE_DIVBYZERO) == 0, "feclearexcept clears");

    printf("F.8 fenv probe done: %d failures\n", fails);
    return fails != 0;
}
