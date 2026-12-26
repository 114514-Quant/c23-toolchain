/* double -> unsigned conversions per C23 F.4: out-of-range (x <= -1,
   x >= 2^N, NaN, +-Inf) raises FE_INVALID and keeps the gcc-compatible
   wrap value; -1 < x <= -0 is in range (no FE_INVALID); in-range values
   with a fraction must NOT raise FE_INEXACT (truncating cvttsd2si). */
// FEATURES: lang.type.float-conv lang.type.unsigned-wrap lang.type.nan-inf libc.fenv.FE_INVALID libc.fenv.FE_INEXACT libc.fenv.FE_ALL_EXCEPT libc.fenv.feclearexcept libc.fenv.fetestexcept
#include <fenv.h>
volatile double m10 = -10.0;
volatile double m1 = -1.0;
volatile double m256 = -256.0;
volatile double mh = -0.5;
volatile double mz = -0.0;
volatile double p25 = 2.5;
volatile double t31 = 2147483648.0;            /* 2^31 */
volatile double t32m1 = 4294967295.0;          /* 2^32-1 */
volatile double t32 = 4294967296.0;            /* 2^32 */
volatile double t63 = 9223372036854775808.0;   /* 2^63 */
volatile double t64m2048 = 18446744073709549568.0; /* 2^64-2048 */
volatile double t64 = 18446744073709551616.0;  /* 2^64 */
volatile double nq, pinf, minf;
static void clr(void) { feclearexcept(FE_ALL_EXCEPT); }
static int inv(void) { return fetestexcept(FE_INVALID) != 0; }
static int inx(void) { return fetestexcept(FE_INEXACT) != 0; }
int main(void) {
    nq = 0.0 / 0.0; pinf = 1.0 / 0.0; minf = -1.0 / 0.0;
    /* unsigned int */
    clr(); volatile unsigned a1 = m10;
    if (a1 != 4294967286u) return 1;   /* gcc wrap value */
    if (!inv()) return 2;              /* out of range: FE_INVALID */
    clr(); volatile unsigned a2 = m1;
    if (a2 != 4294967295u) return 3;
    if (!inv()) return 4;
    clr(); volatile unsigned a3 = mh;
    if (a3 != 0u) return 5;            /* -0.5 is in range -> 0 */
    if (inv()) return 6;               /* no INVALID (INEXACT may set) */
    clr(); volatile unsigned a4 = mz;
    if (a4 != 0u) return 7;
    if (inv() || inx()) return 8;
    clr(); volatile unsigned a5 = p25;
    if (a5 != 2u) return 9;
    if (inv()) return 10;
    clr(); volatile unsigned a6 = t31;
    if (a6 != 2147483648u) return 11;
    if (inv() || inx()) return 12;
    clr(); volatile unsigned a7 = t32m1;
    if (a7 != 4294967295u) return 13;
    if (inv() || inx()) return 14;
    clr(); volatile unsigned a8 = t32;
    if (a8 != 0u) return 15;           /* wrap */
    if (!inv()) return 16;
    clr(); volatile unsigned a9 = nq;
    if (a9 != 0u) return 17;
    if (!inv()) return 18;
    clr(); volatile unsigned a10 = pinf;
    if (a10 != 0u) return 19;
    if (!inv()) return 20;
    clr(); volatile unsigned a11 = minf;
    if (a11 != 0u) return 21;
    if (!inv()) return 22;
    /* unsigned long */
    clr(); volatile unsigned long b1 = m256;
    if (b1 != 18446744073709551360UL) return 23;
    if (!inv()) return 24;
    clr(); volatile unsigned long b2 = mh;
    if (b2 != 0UL) return 25;
    if (inv()) return 26;
    clr(); volatile unsigned long b3 = t63;
    if (b3 != 9223372036854775808UL) return 27;  /* exactly representable */
    if (b3 == 0) return 28;
    if (inv() || inx()) return 29;               /* no flags at all */
    clr(); volatile unsigned long b4 = t64m2048;
    if (b4 != 18446744073709549568UL) return 30;
    if (inv() || inx()) return 31;
    clr(); volatile unsigned long b5 = t64;
    if (b5 != 0UL) return 32;
    if (!inv()) return 33;
    clr(); volatile unsigned long b6 = nq;
    if (b6 != 9223372036854775808UL) return 34;
    if (!inv()) return 35;
    clr(); volatile unsigned long b7 = pinf;
    if (b7 != 0UL) return 36;
    if (!inv()) return 37;
    clr(); volatile unsigned long b8 = minf;
    if (b8 != 9223372036854775808UL) return 38;
    if (!inv()) return 39;
    /* narrower unsigned targets */
    clr(); volatile unsigned char c1 = 300.5;
    if (c1 != 44) return 40;
    if (!inv()) return 41;
    clr(); volatile unsigned char c2 = m1;
    if (c2 != 255) return 42;
    if (!inv()) return 43;
    clr(); volatile unsigned short s1 = 65536.0;
    if (s1 != 0) return 44;
    if (!inv()) return 45;
    clr(); volatile unsigned short s2 = m1;
    if (s2 != 65535) return 46;
    if (!inv()) return 47;
    return 0;
}
