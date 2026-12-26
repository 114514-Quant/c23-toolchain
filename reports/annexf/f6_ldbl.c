/* Annex F probe: long double (x87 80-bit) — precision, modes, flags, conversions */
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <fenv.h>
#include <float.h>

static int fails = 0;
#define CHECK(cond, name) do { \
    if (cond) printf("PASS %s\n", (name)); \
    else { printf("FAIL %s\n", (name)); fails++; } } while (0)

int main(void) {
    printf("LDBL_MANT_DIG=%d LDBL_DIG=%d LDBL_MAX_EXP=%d\n",
           LDBL_MANT_DIG, LDBL_DIG, LDBL_MAX_EXP);
    printf("LDBL_EPSILON=%La LDBL_MIN=%La\n", LDBL_EPSILON, LDBL_MIN);

    volatile long double one = 1.0L, three = 3.0L;
    long double third = one / three;
    printf("1/3 = %La\n", third);
    CHECK(third == 0xa.aaaaaaaaaaaaaaabp-5L, "1/3 has 64-bit mantissa (0xa.aaaaaaaaaaaaaaabp-5)");

    /* x87 arithmetic under rounding modes: MXCSR-only fenv means x87 ignores modes */
    fesetround(FE_UPWARD);
    long double up = one / three;
    fesetround(FE_DOWNWARD);
    long double down = one / three;
    fesetround(FE_TONEAREST);
    long double near_ = one / three;
    printf("1/3L: near=%La up=%La down=%La\n", near_, up, down);
    if (up == down) printf("NOTE long double arithmetic ignores fesetround (x87 CW untouched)\n");
    else printf("NOTE long double arithmetic honors fesetround\n");

    /* x87 flags visibility */
    feclearexcept(FE_ALL_EXCEPT);
    volatile long double z = 0.0L;
    long double dv = one / z;
    (void)dv;
    printf("flags after 1L/0L: divzero=%d invalid=%d\n",
           fetestexcept(FE_DIVBYZERO) != 0, fetestexcept(FE_INVALID) != 0);
    if (fetestexcept(FE_DIVBYZERO)) printf("NOTE x87 division flags visible\n");
    else printf("NOTE x87 division flags NOT visible via fetestexcept\n");

    /* long double -> double/float conversions */
    long double big = 0x1.ffffffffffffffffffffffffffffp+16383L;
    double bd = (double)big;
    CHECK(isinf(bd), "(double)huge long double -> inf");
    long double ld = 0.1L;
    double dd = (double)ld;
    CHECK(dd == 0.1, "(double)0.1L == 0.1");
    float ff = (float)ld;
    CHECK(ff == 0.1f, "(float)0.1L == 0.1f");

    /* double -> long double exact */
    long double fromd = 0.1;
    CHECK(fromd == (long double)0.1 && fromd != 0.1L, "(long double)0.1 extends double exactly (differs from 0.1L)");

    /* printf */
    printf("printf %Lf: %Lf\n", 0.1L);
    printf("printf %La: %La\n", 1.0L / 3.0L);
    printf("printf %Lg: %Lg\n", 1.0L / 7.0L);

    /* strtold */
    long double sv = strtold("0.1", NULL);
    printf("strtold 0.1 = %La\n", sv);
    CHECK(sv == 0.1L, "strtold(0.1) == 0.1L");

    /* sqrtl/fmal on long double */
    volatile long double two = 2.0L;
    printf("sqrtl(2) = %La\n", sqrtl(two));
    CHECK(sqrtl(two) == 0x1.6a09e667f3bcc908p+0L, "sqrtl(2) correctly rounded");
    long double fm = fmal(one, three, -2.0L);
    CHECK(fm == 1.0L, "fmal(1,3,-2) == 1");

    printf("long double probe done: %d failures\n", fails);
    return fails != 0;
}
