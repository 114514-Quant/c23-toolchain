/* float/double/long double -> unsigned conversions are truncating
   (cvttsd2si / fisttp): the result and the raised flags must be identical
   under all four rounding modes. */
// FEATURES: lang.type.float-conv lang.type.unsigned-wrap libc.fenv.fesetround libc.fenv.FE_TONEAREST libc.fenv.FE_UPWARD libc.fenv.FE_DOWNWARD libc.fenv.FE_TOWARDZERO libc.fenv.FE_INVALID libc.fenv.FE_ALL_EXCEPT libc.fenv.feclearexcept libc.fenv.fetestexcept
#include <fenv.h>
volatile double d25 = 2.5;
volatile double dmh = -0.5;
volatile double dm1 = -1.0;
volatile double d63 = 9223372036854775808.0;   /* 2^63 */
volatile float f25 = 2.5f;
volatile float fmh = -0.5f;
volatile float fm1 = -1.0f;
volatile long double l25 = 2.5L;
volatile long double lmh = -0.5L;
volatile long double lm1 = -1.0L;
static void clr(void) { feclearexcept(FE_ALL_EXCEPT); }
static int inv(void) { return fetestexcept(FE_INVALID) != 0; }
static int modes[] = { FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO };
int main(void) {
    for (int i = 0; i < 4; i++) {
        if (fesetround(modes[i])) return 100 + i;
        clr(); volatile unsigned long a = d25;
        if (a != 2UL) return 1;
        if (inv()) return 2;
        clr(); volatile unsigned long b = dmh;
        if (b != 0UL) return 3;
        if (inv()) return 4;
        clr(); volatile unsigned long c = d63;
        if (c != 9223372036854775808UL) return 5;
        if (inv()) return 6;
        clr(); volatile unsigned d = dm1;
        if (d != 4294967295u) return 7;
        if (!inv()) return 8;
        clr(); volatile unsigned e = f25;
        if (e != 2u) return 9;
        if (inv()) return 10;
        clr(); volatile unsigned f = fmh;
        if (f != 0u) return 11;
        if (inv()) return 12;
        clr(); volatile unsigned g = fm1;
        if (g != 4294967295u) return 13;
        if (!inv()) return 14;
        clr(); volatile unsigned long h = l25;
        if (h != 2UL) return 15;
        if (inv()) return 16;
        clr(); volatile unsigned long j = lmh;
        if (j != 0UL) return 17;
        if (inv()) return 18;
        clr(); volatile unsigned k = lm1;
        if (k != 4294967295u) return 19;
        if (!inv()) return 20;
    }
    if (fesetround(FE_TONEAREST)) return 101;
    return 0;
}
