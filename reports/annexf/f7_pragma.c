/* Annex F probe: pragmas (FENV_ACCESS/FP_CONTRACT), FLT_ROUNDS, NaN payloads */
#include <stdio.h>
#include <math.h>
#include <fenv.h>
#include <float.h>
#include <string.h>

#pragma STDC FENV_ACCESS ON
#pragma STDC FP_CONTRACT ON

static int fails = 0;
#define CHECK(cond, name) do { \
    if (cond) printf("PASS %s\n", (name)); \
    else { printf("FAIL %s\n", (name)); fails++; } } while (0)

int main(void) {
    printf("program compiled with #pragma STDC FENV_ACCESS ON / FP_CONTRACT ON\n");
    printf("(if this line prints, the pragmas were accepted or silently ignored)\n");

    /* FLT_ROUNDS should reflect the dynamic mode (C23 7.7.3p4, Annex F.2.1) */
    printf("FLT_ROUNDS at start = %d\n", FLT_ROUNDS);
    fesetround(FE_UPWARD);
    printf("FLT_ROUNDS after fesetround(FE_UPWARD) = %d (want 2)\n", FLT_ROUNDS);
    int tracks = (FLT_ROUNDS == 2);
    fesetround(FE_DOWNWARD);
    if (FLT_ROUNDS != 3) tracks = 0;
    fesetround(FE_TONEAREST);
    if (FLT_ROUNDS != 1) tracks = 0;
    if (tracks) printf("NOTE FLT_ROUNDS tracks the dynamic mode\n");
    else printf("NOTE FLT_ROUNDS does NOT track the dynamic mode (static)\n");

    /* NaN payloads: __builtin_nanf("...") and nan() */
    float pf = __builtin_nanf("0x1234");
    union { float f; unsigned u; } upf = { pf };
    printf("__builtin_nanf(\"0x1234\") bits = %08x\n", upf.u);
    if (upf.u == 0x7fc00000u) printf("NOTE payload string IGNORED (default qNaN)\n");
    else printf("NOTE payload string honored\n");

    double nd = nan("tag");
    union { double d; unsigned long long u; } und = { nd };
    printf("nan(\"tag\") bits = %016llx\n", und.u);
    if (und.u == 0x7ff8000000000000ull) printf("NOTE nan() payload IGNORED\n");
    else printf("NOTE nan() payload honored\n");

    double npx = __builtin_nan("0x1");
    union { double d; unsigned long long u; } unpx = { npx };
    printf("__builtin_nan(\"0x1\") bits = %016llx\n", unpx.u);

    /* sNaN quieting through library */
    volatile double sn = DBL_SNAN;
    double q = sn * 1.0;
    printf("sNaN*1: signaling=%d isnan=%d\n", issignaling(q), isnan(q));

    /* FP_CONTRACT: a*b+c must not be contracted into fma unless allowed;
       detect via double-rounding witness at -O2 (see f9_opt) */
    volatile double a = 0x1.0000000000001p+0, b = 0x1.0000000000001p+0, c = -1.0;
    double r = a * b + c;
    printf("a*b+c = %a\n", r);

    printf("pragma probe done: %d failures\n", fails);
    return fails != 0;
}
