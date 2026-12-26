/* FIX-P2-MAN115 (RO-AF finding 6): FLT_ROUNDS reflects the current dynamic
   rounding direction (5.2.4.2.2) — 1 nearest, 2 upward, 3 downward, 0 toward
   zero — including after fesetenv / feupdateenv restore a saved mode, and is
   unchanged by a rejected fesetround argument.  FLT/DBL_IS_IEC_60559 are 1;
   LDBL_IS_IEC_60559 is 0 (x87 extended is a non-IEC 60559 extension, plan A).
   No oracle: gcc 13 + glibc define FLT_ROUNDS as the constant 1 and
   LDBL_IS_IEC_60559 as 1, so the expected values are the 5.2.4.2.2 ones. */
#include <fenv.h>
#include <float.h>
#include <stdio.h>
// FEATURES: libc.float.FLT_ROUNDS libc.float.FLT_IS_IEC_60559 libc.float.DBL_IS_IEC_60559 libc.float.LDBL_IS_IEC_60559 libc.fenv.fesetround libc.fenv.fegetenv libc.fenv.fesetenv
// ORACLE: none
static int rounds_in_callee(void) { return FLT_ROUNDS; }
int main(void)
{
    static const int modes[4] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    for (int m = 0; m < 4; m++) {
        fesetround(modes[m]);
        printf("mode%d FLT_ROUNDS=%d callee=%d\n", m, FLT_ROUNDS, rounds_in_callee());
    }
    fesetround(FE_DOWNWARD);
    int bad = fesetround(0x1234);
    printf("rejected=%d FLT_ROUNDS=%d\n", bad != 0, FLT_ROUNDS);
    fenv_t env;
    fegetenv(&env);
    fesetround(FE_UPWARD);
    printf("changed FLT_ROUNDS=%d\n", FLT_ROUNDS);
    fesetenv(&env);
    printf("restored FLT_ROUNDS=%d\n", FLT_ROUNDS);
    fesetenv(FE_DFL_ENV);
    printf("default FLT_ROUNDS=%d\n", FLT_ROUNDS);
    printf("IS_IEC_60559 %d %d %d\n", FLT_IS_IEC_60559, DBL_IS_IEC_60559, LDBL_IS_IEC_60559);
    return 0;
}
